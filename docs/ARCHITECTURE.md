# Arquitectura de SimulIDE (auditoría F0)

Upstream: https://github.com/Arcachofo/SimulIDE-dev — commit fijado
`582f3159090757c2ab9b10365dd6ac5738570b4b` (2026-12-12, "Displays: fix several issues"),
rama `master`, sin submódulos. Versión declarada: `2.1.0-RC1` (`SimulIDE.pri`).

Leyenda: **[V]** verificado leyendo el código · **[H]** hipótesis pendiente de prueba.

## 1. Mapa de directorios

| Ruta | Líneas aprox. | Contenido | Límite conceptual (AGENTS §3) |
|---|---|---|---|
| `src/simulator/` | 3,7 k | Motor: `Simulator`, `CircMatrix`, `eNode`, `ePin`, `eElement`, modelos eléctricos base (`elements/`) | Core / Simulation |
| `src/components/` | 40 k | Componentes de usuario (pasivos, activos, lógica, fuentes, medidores, salidas, MCU, subcircuitos) | Models |
| `src/gui/` | 25 k | Ventana, lienzo (`circuitwidget/`), editor de código y depuradores, plots, propiedades, test por lotes | UI / Schematic / Instruments |
| `src/microsim/` | 12,6 k | Infraestructura MCU común: puertos, timers, UART/SPI/TWI, ADC, interrupciones, núcleo scripted y puente QEMU | Simulation (MCU) |
| `src/interop/` | 0,7 k | Importadores de símbolos de KiCad, Eagle y EasyEDA a `.package` (solo QtCore, ADR 0006) | Interop |
| `src/angel/` | 74 k | AngelScript 2.x embebido (terceros, zlib) | Automation/scripting |
| `src/plugins/` | — | `PluginManager` (QPluginLoader) e interfaz `AppIface` | — |
| `plugins/` | 26 k | Plugins compilados aparte: `avr`, `pic`, `i51`, `mcs65`, `z80`, `stm32`, `espressif`, `testplugin` | MCU |
| `resources/` | — | Datos, ayuda, sintaxis, compiladores, fuentes Ubuntu, iconos, traducciones `.ts` | UI |
| `build_XX/` | — | `SimulIDE_Build.pro` → incluye `SimulIDE.pri` | Build |

Punto de entrada: `src/main.cpp` → `QApplication` + `MainWindow`. Argumentos: `-nogui`,
`-test <carpeta>` (test por lotes), `-screenshot <png>` (guarda la ventana a 1440×900 y
sale; funciona con `QT_QPA_PLATFORM=offscreen`), o ruta a `.sim1/.sim2`.
`-importsym <lib.kicad_sym|.lbr|.json> <carpeta>` va antes de crear la ventana (`QCoreApplication`,
sin pantalla) y sale con 0, o 1 si la biblioteca no se puede leer.

Tema: `ThemeManager` define los colores de cada modo (oscuro por defecto, clave
`uiTheme` en `simulide.ini`), la paleta Qt y los colores del lienzo, y aplica
`src/gui/theme/ui.qss` sustituyendo sus marcadores `@nombre@`. Las formas son las mismas
en los dos modos.

Ventana (`MainWindow`, desde 2026-12-13): `CircuitWidget` es el widget central; el panel
lateral (`QTabWidget`: componentes, bibliotecas, archivos) y `EditorWindow` van en
`QDockWidget` (`ComponentsDock`, `EditorDock`, `PropertiesDock`). El cambio de selección
de `Circuit` (en cola) llama a `MainWindow::inspectSelection()`, que abre las propiedades
del único componente seleccionado; `Component::slotProperties()` incrusta su `PropDialog`
en el dock mediante `showInInspector()` o, con el dock cerrado, lo muestra como ventana. La disposición se guarda en
`simulide.ini` (`windowState`, versión 1). `-nogui` oculta los paneles y no guarda nada.
`Simulator::self()` vale nulo tras destruirse el simulador; los objetos que pueden
sobrevivirle al cerrar (`eElement`, `Updatable`, `Socket`) lo comprueban [V].

## 2. Motor de simulación [V]

### 2.1 Modelo de tiempo
- Tiempo de circuito `m_circTime` en **picosegundos** (`uint64_t`); arranca en 1 porque
  `eventTime == 0` significa "sin evento pendiente".
- Un `QTimer` en el hilo GUI (`Simulator::timerEvent`, 50 ms por defecto = 20 FPS) lanza
  `runCircuit()` en un hilo de `QtConcurrent`. Cada tick avanza `m_psPF = psPerSec / fps`
  picosegundos de circuito. Velocidad por defecto 1e12 ps/s = tiempo real.
- El tiempo de simulación **está separado** del reloj de pared: el reloj solo decide cuánto
  avanzar por tick. Si el hilo no termina a tiempo, el siguiente tick lo detiene
  (`SIM_WAITING`) y espera.

### 2.2 Cola de eventos
- Lista simplemente enlazada ordenada por tiempo (`m_firstEvent`, enlaces intrusivos
  `eElement::nextEvent`). Inserción O(n).
- **Un solo evento pendiente por elemento.** `addEventAt()` descarta silenciosamente un
  segundo evento del mismo elemento (solo `m_warning = 200` → `qDebug`). **En este árbol**
  se cuentan en `Simulator::droppedEvents()` [V]. El DAC de upstream lo usaba para agrupar
  cambios y perdía transiciones con entrada más rápida que su retardo [V]; en este árbol
  usa la cola de `IoComponent` (ver
  `tests/circuits/README.md` §Eventos descartados).
- Eventos con igual timestamp se ejecutan en lote; después se llama a `solveCircuit()`.

### 2.3 Solver analógico
- **Análisis nodal** (no MNA): toda fuente de tensión es un equivalente Norton
  (corriente `V·G` + admitancia, p. ej. `IoPin`, `Battery`). La masa es un pin a 0 V con
  impedancia baja (`low_imp = 1e-7`, `high_imp = 1e7`).
- `eNode` acumula admitancias (`stampAdmitance`, `addSingAdm`) y corrientes
  (`stampCurrent`); al cambiar se encola en `m_changedNode` y `stampMatrix()` escribe en
  `CircMatrix`.
- `CircMatrix::analyze()` separa el circuito en **grupos conexos**; cada grupo tiene su
  matriz densa. Los nodos aislados se resuelven solos (`V = I/G`, o 0 si `G == 0`).
- Factorización LU de **Crout sin pivotaje**; solo se refactoriza un grupo si cambió una
  admitancia; si solo cambian corrientes, solo sustitución.
- Diagonal nula: la columna se salta y la tensión del nodo se fuerza a **0 V**; un nodo
  aislado sin admitancia nunca se resuelve y se queda en 0 V. En upstream ambos casos eran
  silenciosos (el aviso "Probably Circuit Error" estaba comentado). **En este árbol** se
  conservan esos valores, pero se marca `Simulator::circuitError()` y se muestra el aviso
  (pivote ≤ 1e-12·diagonal original, o nodo aislado sin conexiones de admitancia). Ver
  `tests/circuits/README.md` §Simulación inválida.
- Fuentes ideales en conflicto (p. ej. 5 V y 3 V unidas): el modelo Norton da la media
  ponderada (4 V) [V]. **En este árbol** `eNode::checkSources()` lo marca como
  `circuitError()` sin cambiar el valor.

### 2.4 No linealidades
- Elementos no lineales (diodo, BJT, MOSFET, JFET, LED) se registran en `m_nonLinear`
  y ajustan su linealización en `voltChanged()` (Newton-Raphson por componente con
  limitación de paso y `gmin` creciente, ver `e-diode.cpp`).
- Bucle hasta convergencia; criterio del diodo: |ΔV| < 10 mV. Límite global
  `m_maxNlstp = 100000` iteraciones → aviso "NonLinear Not Converging" y se continúa.

### 2.5 Elementos reactivos
- `AnalogClock` emite un evento periódico (`reaStep`, por defecto 1 µs) que llama a
  `runEvent()` de cada `eReactive`.
- Condensador: `R = dt/C`, `Ieq = V·G` → **Euler implícito (backward Euler)** con paso fijo.
  Bobina: `R = L/dt`. Sin control de error ni paso adaptativo.
- **Desfase de un paso [V]:** `eReactive::stamp()` deja el condensador como resistencia
  `dt/C` con `Ieq = 0`, y la primera resolución en t = 0 ya equivale a un paso de Euler
  implícito. Por eso la tensión en el instante t corresponde a `t/dt + 1` pasos: el estado
  reactivo va `reaStep` por delante del tiempo de simulación. RC 1 kΩ/1 µF a 1 ms: medido
  3,16152196 V = 5·(1−1,001⁻¹⁰⁰¹), frente a 3,160603 V analítico (+0,03 %). Lo fija
  `tests/circuits/analog/rc_*_engine_characterization.sim2`.
- **Orden de eventos y resolución [V]:** los eventos de un mismo instante se ejecutan
  antes de `solveCircuit()`, así que un elemento que lee tensiones en su `runEvent()` en T
  ve la solución de T − paso, no la de T.

### 2.6 Digital y MCU
- Lógica: `IoPin` cambia estado ajustando impedancia/tensión de salida; las
  transiciones se programan como eventos (`e-clocked_device`, retardos de propagación).
- MCU: `src/microsim` define puertos, módulos e interrupciones; los núcleos concretos
  (AVR derivado de simavr, PIC, 8051, 6502, Z80) viven en `plugins/`.
- STM32 / ESP32: proceso externo QEMU vía `QProcess` + memoria compartida POSIX
  (`shm_open` + `mmap`, `qemudevice.cpp`). Requiere binarios QEMU que **no** están en el
  repositorio (ver BASELINE).
- Núcleo "scripted" y periféricos por script con AngelScript.

### 2.7 Concurrencia
- Estado compartido GUI ↔ hilo del solver sin primitivas de sincronización:
  `m_state` es `volatile` (no `std::atomic`); la animación lee tensiones antes de lanzar el
  hilo. Los cambios de propiedades usan `pauseSim()/resumeSim()` (`setResSafe`).
  [H] posibles carreras de datos; candidato a ThreadSanitizer.

## 3. Acoplamiento motor ↔ UI [V]

El motor **no es comprobable sin la ventana**:
- `simulator.cpp` incluye y llama a `CircuitWidget`, `InfoWidget`, `EditorWindow`,
  `MainWindow`, `Circuit` (mensajes, errores, animación, `createNodes()` lee
  `Circuit::self()->m_pinMap`).
- `analogclock.cpp`, `e-diode.cpp`, `e-clocked_device.cpp`, `mcu.cpp`, `qemudevice.cpp`
  también llaman a widgets.
- Singletons globales (`Simulator::self()`, `CircMatrix::self()`, `AnalogClock::self()`).
- 110 ficheros de `src/components` incluyen `simulator.h`; los componentes heredan a la vez
  de `Component` (QGraphicsItem) y `eElement` (multi-herencia UI+modelo).

## 4. Persistencia [V]
- Formato `.sim2` (y lectura de `.sim1`): XML plano con raíz
  `<circuit version=... stepSize stepsPS NLsteps reaStep ...>` y `<item itemtype=... >`
  con propiedades como atributos. Pueden incrustarse imágenes en hex (`BckGndData`).
- `Circuit::saveString()` escribía con `QFile` directamente, sin comprobar errores. **En
  este árbol** usa `QSaveFile` (atómico). Copia de respaldo periódica `backup.sim2` en la
  ruta de configuración.
- Las propiedades numéricas se serializan con `NumProp::getStr()`: 15 cifras
  significativas en este árbol (upstream: 6, perdía precisión).
- Firmware: carga `.hex` (y otros según depurador/compilador configurado).

## 5. Pruebas existentes [V]
- `-test <carpeta>` → `BatchTest` carga cada `.sim1/.sim2`, enciende y espera a que las
  "unidades de prueba" (`TestUnit`, o `PlotBase` con `testTime`) informen.
- Defectos de upstream (ya corregidos en este árbol, ver `MODIFICATIONS.md`):
  - `TestUnit::updateStep()` llama a `testCompleted()` solo si `!BatchTest::isRunning()`
    (condición invertida): durante un lote nunca informaría.
  - Un circuito sin unidades de prueba deja `m_running` a `true` → el lote no avanza.
  - El proceso no termina al acabar el lote (no hay `exit`).
- No hay pruebas unitarias del núcleo ni CI en el repositorio. No hay circuitos de
  ejemplo en el repositorio (solo 6 `.sim2` de placas dentro de `plugins/`).

## 6. Build [V]
- qmake + Qt 5 (`SimulIDE.pri`), `CONFIG *= c++11`. CMake admite además Qt 6 (C++17,
  `-DSIMULIDE_QT_MAJOR=6`, ADR 0003). Se pide `-Ofast`, pero qmake añade
  `-O2` detrás y lo anula: **sin fast-math** en release [V, `__FAST_MATH__` ausente]. Si
  alguien quita el `-O2`, entraría `-ffast-math`, que rompe la detección de NaN/Inf.
- El paso `runLrelease` ejecuta `lrelease` y mueve los `.qm` a `resources/qm`.
- Plugins: `plugins/build_plugins.sh` → cada `plugins/<n>/build.sh` (salida en
  `plugins/<n>/build/bin`). `stm32` y `espressif` dependen de archivos de
  la preparación de QEMU de upstream que no están en el repositorio [V]; se omiten (exit
  77 en su `build.sh`) en vez de colgar qmake. Con CMake: `plugins/CMakeLists.txt`,
  salida en `<build>/plugins/bin` (ADR 0002).
- Los plugins se cargan desde `$XDG_DATA_HOME/simulide/data`, la carpeta de usuario o las
  carpetas del instalador (`ComponentList::LoadCompSetAt`), no desde la carpeta del
  ejecutable [V].
- Al arrancar, `Installer` consultaba `simulide.com` para buscar actualizaciones [V]. En
  este árbol solo lo hace si el usuario lo activa (`netUpdateCheck`); instalar o actualizar
  desde el panel sigue siendo una acción manual.
- Bloqueos Qt 6 detectados: `QTextStream::setCodec` (7 ficheros), `QStringRef` (1),
  Qt Multimedia (2). Migración = F1, tras paridad.

## 7. Incertidumbres abiertas
- Reproducibilidad: los biestables (`FlipFlopBase::stamp`) arrancan en un estado
  aleatorio con `std::rand()` sin semilla [V]; el resultado depende del historial del
  proceso. Decidir si fijar una semilla por simulación.
- Los medidores calculan su lectura en el hilo de la GUI, sin sincronización con el solver.
- Comportamiento real de los ejemplos MCU (sin firmware de referencia en repo).
- Exactitud de BJT/MOSFET/JFET frente a ngspice: sin medir.
- Qué modelos de `components/micro` pierden transiciones por
  eventos descartados.
