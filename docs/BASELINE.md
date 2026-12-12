# Línea base F0

Fecha: 2026-12-12. Todo lo que aparece como OK aquí se ejecutó de verdad.

## Entorno
- Debian 13.8 (trixie) x86_64, kernel 6.12, 12 núcleos, 31 GiB de RAM.
- g++ 14.2.0 (Debian 14.2.0-19), GNU make, zlib1g-dev 1.3.1.
- Qt 5.15.15 de los paquetes de Debian; QMake 3.1.
- Upstream: `https://github.com/Arcachofo/SimulIDE-dev.git`, `master` @
  `582f3159090757c2ab9b10365dd6ac5738570b4b` (2026-12-12).

## Dependencias
```bash
sudo apt-get install -y qtbase5-dev qtbase5-dev-tools qtmultimedia5-dev libqt5svg5-dev libqt5serialport5-dev qttools5-dev-tools libqt5multimedia5-plugins
```
Versiones instaladas: qtbase5-dev 5.15.15+dfsg-6+deb13u1, qtmultimedia5-dev 5.15.15-2,
libqt5svg5-dev 5.15.15-2, libqt5serialport5-dev 5.15.15-2, qttools5-dev-tools 5.15.15-6,
libqt5multimedia5-plugins 5.15.15-2.

## Compilación de la aplicación — OK
```bash
cd build_XX && qmake && make -j12
```
- Resultado: `build_XX/executables/SimulIDE_2.1.0-RC1/simulide` (11 MB), sin dependencias
  `not found` en `ldd`.
- Tiempo: 1 min 9 s de reloj (12 min de CPU).
- 17 avisos: 13 por `QProcess::start(QString)` obsoleto y 4 `-Wmaybe-uninitialized`.
- **Único cambio necesario** (bloqueo de build): `SimulIDE.pri`, en el paso `runLrelease`
  las rutas no iban entre comillas y fallaba si la ruta del repositorio contiene espacios
  (`lrelease error: Cannot open /media/rebelbyte/Conocimientos`). Se han entrecomillado las
  rutas y el glob se deja fuera de las comillas.
- Compilación dentro del árbol: genera `build_XX/Makefile`, `ui_*.h`, `build/` y
  `executables/` sin rastrear (el repositorio no tiene `.gitignore`). Los `.qm` regenerados
  en `resources/qm` coinciden con los versionados (git no muestra cambios).
- Flags efectivos: `-Ofast -O2`. El `-O2` que añade qmake detrás anula `-Ofast`:
  `__FAST_MATH__` **no** se define (comprobado con `g++ -Ofast -O2 -dM -E`). No hay
  fast-math en la build de release.

## Compilación de la aplicación con CMake + Ninja — OK (en paralelo a qmake)
```bash
cmake -S . -B build_cmake -G Ninja -DSIMULIDE_QT_MAJOR=5
cmake --build build_cmake
tests/run_circuit_tests.sh build_cmake/executables/SimulIDE_2.1.0-RC1/simulide
```
- cmake 3.31.6, ninja (Debian 13). 70 s, los mismos 17 avisos que qmake.
- Resultados de la suite idénticos a los del binario de qmake, valor a valor. Detalle y
  decisión en `docs/adr/0001-cmake-build.md`.
- El mismo build compila los plugins (`<build>/plugins/bin/lib<n>.so`), con tablas de
  símbolos idénticas a las de qmake (`docs/adr/0002-cmake-plugins.md`).

## Compilación con Qt 6 (CMake) — OK
```bash
sudo apt-get install -y qt6-base-dev qt6-svg-dev qt6-serialport-dev qt6-multimedia-dev qt6-tools-dev qt6-l10n-tools
cmake -S . -B build_qt6 -G Ninja     # Qt 6 es el valor por defecto desde 2026-12-12
cmake --build build_qt6
tests/run_circuit_tests.sh build_qt6/executables/SimulIDE_2.1.0-RC1/simulide
```
- Qt 6.8.2 (Debian 13). App y 6 plugins; resultados de la suite idénticos a Qt 5, valor a
  valor. 17 avisos de APIs obsoletas en Qt 6. GUI probada a mano en pantalla: funciona. Detalle en
  `docs/adr/0003-qt6.md`.

## Compilación de los plugins
```bash
JOBS=12 bash plugins/<nombre>/build.sh
```
| Plugin | Resultado |
|---|---|
| avr, pic, i51, mcs65, z80, testplugin | OK, `plugins/<n>/build/bin/lib<n>.so`. En build limpio, 5 avisos `-Wmaybe-uninitialized` en avr (`avradc.cpp`, `avrtimer.cpp`); el «0 avisos» anterior venía de un build incremental |
| stm32, espressif | **OMITIDOS**: dependen de archivos que genera el paso de preparación de QEMU de upstream (`scripts/stage-qemu.sh`, no publicado): `resources/qemu_linux.qrc`, el binario QEMU, las ROM y `bin/esp32/esp32.efuse` (espressif) y `src/stm32assets.h` (stm32). Su `build.sh` lista lo que falta y sale con 77 |

Upstream: la falta de `qemu_linux.qrc` hacía que qmake regenerase el Makefile en un
bucle infinito (978 regeneraciones en 60 s) y `build_plugins.sh` se colgaba. Corregido:
el `.qrc` solo se incluye si existe y `build_plugins.sh` cuenta como omitido un plugin
que sale con 77. Verificado: el build completo termina con salida 0 (6 compilados, 2
omitidos).

## Pruebas de humo — ejecutadas
Aislamiento: `XDG_DATA_HOME=<tmp>` (no toca `~/.local/share`), `QT_QPA_PLATFORM=offscreen`
y `unshare -rn` (sin red).

| Comprobación | Resultado |
|---|---|
| Arranque `-nogui` | OK, sigue en ejecución hasta el `timeout` |
| Carga de plugins (copiados a `$XDG_DATA_HOME/simulide/data`) | OK: libavr, libi51, libmcs65, libpic, libz80 y sus conjuntos de componentes (también los `.so` de CMake en el binario de CMake) |
| Conexión de red al arrancar | **No** (corregido): upstream contactaba con `simulide.com` a los 5 s. Ahora solo si el usuario activa «Check for updates at start» (`netUpdateCheck=1`); un `autoUpdt=1` heredado de upstream no cuenta. Verificado arrancando la GUI con configuración limpia, con `autoUpdt=1` y con `netUpdateCheck=1` |
| Circuitos de placa (6 `.sim2`) | Sin probar: los 6 son STM32/ESP y dependen de los plugins QEMU, que no compilan |
| `-test` con AND 2 entradas, versión upstream sin cambios | Carga, crea 9 eElements y 3 eNodes, simula y se detiene. **No informa ni de PASA ni de FALLA** y no termina, tanto con la tabla correcta como con la incorrecta |
| `-test` tras corregir el harness (ver abajo) | `tests/run_circuit_tests.sh` → `digital` sale con 0, `negative` sale con 1; 10 de 10 ejecuciones idénticas; reintroduciendo el defecto, el script falla (timeout) |

## Pruebas de referencia de AGENTS §7
| Prueba | Estado |
|---|---|
| Divisor 5 V con 2×1 kΩ | **PASA**: medido 2,5 V (esperado 2,5 V ± 1 µV) |
| RC 1 kΩ / 1 µF | **PASA**: medido 3,16152196 V (analítico 3,160603 V ± 1,5 mV; caracterización 3,161522 V ± 1 µV) |
| Red resistiva / Kirchhoff | **PASA**: 4 redes, 11 nodos, todos ± 1 µV de la solución racional exacta (puente, DAC R-2R, dos fuentes, 10 Ω–1 MΩ); KCL acotado por tol·ΣG; 10 de 10 ejecuciones idénticas; sabotaje del solver detectado |
| Puertas lógicas (AND 2 entradas) | **PASA** (más un control negativo que falla) |
| Simulación inválida | **PASA**: nodo flotante, matriz singular, interruptor abierto colgando y fuente de corriente abierta producen el diagnóstico `circuitError()`; ningún circuito válido lo produce; dos fuentes ideales unidas con tensiones distintas también lo producen, y dos iguales no |
| Eventos descartados | **Contados**: `droppedEvents()`; un circuito de prueba debe declararlos. El DAC perdía transiciones con entrada más rápida que su retardo: **corregido** (cola de salidas). 555 auditado: retardo inercial de 10 ns, sin cambios; monoestable 10 kΩ/100 nF dentro de ± 3,5 µs de la teoría |
| Reloj digital, biestable, contador | **PASA**: frecuencia a 1e-4, ciclo 50 % (reloj) y 25 % (generador), divisor por 2 y contador de 4 bits |
| Medidores | **PASA**: amperímetro (ambos sentidos) y voltímetro con referencia exacta a 1e-9 |
| Persistencia | **PASA**: toda la suite se guarda, se reabre y se ejecuta sobre la copia; guardado atómico y fallo de disco lleno visible. Corregida la pérdida de precisión (6 cifras) al guardar |
| MCU blink, UART | Sin ejecutar |

## Harness de regresión (primer paso de F1) — corregido y verificado
Fallos de upstream corregidos (detalle en `MODIFICATIONS.md`):
1. `TestUnit::updateStep()` tenía la condición invertida (`!BatchTest::isRunning()`).
2. Tras el primer circuito el lote daba por terminado el resto (`m_running` hacía de
   indicador del lote y del circuito a la vez).
3. Un circuito sin unidades de prueba bloqueaba el lote; ahora cuenta como fallo, y hay un
   límite de 30 s por circuito.
4. El proceso no terminaba ni devolvía código de salida; ahora sale con 0, 1 o 2.
5. Segfault al salir con un circuito cargado: `~Pin` accedía a `Circuit::m_pinMap` ya
   destruido (backtrace: `QGraphicsScene::~QGraphicsScene` → `TestUnit::~TestUnit` →
   `Pin::~Pin`). Afectaba a cualquier salida en `-nogui`.

Comando de regresión:
```bash
tests/run_circuit_tests.sh
```
El motor (`src/simulator`) no se ha modificado.

Unidad de prueba analógica `AnalogTest` (nueva, ver `tests/circuits/README.md`):
- El divisor y el RC pasan; las tolerancias se derivan del modelo, no de la observación.
- 10 de 10 ejecuciones dan valores idénticos.
- Sabotajes detectados: leer antes de resolver → falla la caracterización; `dt/C` ×1,001
  en el condensador → fallan el RC analítico y el de caracterización.

Limitaciones que quedan:
- `PlotBase::runEvent()` llama a `BatchTest::testCompleted()` desde el hilo del solver
  (carrera preexistente, sin cambiar).

## Otros fallos preexistentes (sin corregir)
1. ~~Comprobación automática de actualizaciones por red al arrancar~~ (desactivada por defecto).
2. Plugins QEMU no compilables desde el repositorio (faltan los archivos preparados de
   upstream); ya no cuelgan el build, se omiten con la lista de lo que falta.
