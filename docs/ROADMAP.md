# Roadmap

Fases según `AGENTS.md` §6. Son hitos, no fechas.

## F0 — Auditoría y línea base (completada)
- [x] Checkout upstream fijado (`582f315`), licencias e inventario inicial (`THIRD_PARTY.md`).
- [x] Mapa de arquitectura y del motor (`ARCHITECTURE.md`).
- [x] Build reproducible en Debian 13 documentado (`BASELINE.md`); plugins QEMU pendientes.
- [x] Smoke test: arranque y plugins OK; `-test` ejecutado → no informa (defecto).
- [x] Circuitos de referencia mínimos (ver `tests/circuits/README.md`).

## F1 — Antes de tocar el motor (orden obligatorio)
1. **Harness de regresión del núcleo** que no dependa de la ventana:
   - [x] Corregido `TestUnit`/`BatchTest`; `tests/run_circuit_tests.sh` con controles
     positivo y negativo (ver BASELINE).
   - [x] Unidad de prueba analógica `AnalogTest`; divisor y RC automatizados, con una
     prueba de caracterización del motor.
   - [x] Redes resistivas y Kirchhoff (`tests/circuits/resistive`, generadas con
     `tests/tools/gen_resistive.py`).
   - [x] Simulación inválida: diagnóstico `circuitError()` (nodo flotante, pivote nulo)
     con pruebas y comprobación global en el lote.
   - [x] Detectar fuentes ideales en conflicto (`eNode::checkSources`).
   - [x] Corriente y diferencia de tensión (amperímetro y voltímetro, `meters/`);
     tolerancia relativa en las redes resistivas.
   - [x] Digital secuencial: reloj, duty de generador, biestable D, contador de 4 bits.
   - [descartado] Extraer las llamadas a widgets de `Simulator` tras una interfaz para
     ejecutar el motor en un test sin GUI. No se refactoriza (decisión del propietario,
     2026-12-16): `Simulator` llama a la GUI en 9 sitios, pero `Circuit::self()` aparece en
     91 archivos y `CircuitWidget::self()` en 36 componentes. Las pruebas siguen ejecutando
     el binario completo (`tests/run_circuit_tests.sh`).
2. Pruebas de referencia de AGENTS §7 con tolerancias razonadas (RC: tolerancia derivada
   del error de backward Euler con el paso configurado, no relajada a mano).
3. Hacer visibles los errores silenciosos ya identificados (sin cambiar la matemática):
   [x] diagonal nula / nodo flotante → aviso; [x] evento repetido descartado →
   contador (`droppedEvents()`) y declaración obligatoria en las pruebas.
   [x] DAC: perdía transiciones si la entrada cambiaba más rápido que su retardo.
   [x] Auditar 555 (retardo inercial, sin cambios; pruebas de monoestable y reset).
   [ ] Auditar `components/micro` por el mismo patrón.
4. [x] Guardado atómico (`QSaveFile`) y prueba de persistencia en todo el lote; corregida
   la pérdida de precisión al guardar. [x] El editor de propiedades (`NumVal`/`DSpinBox`)
   mostraba y escribía 6 cifras y redondeaba a 6 decimales: al salir del campo volvía a
   leer su texto redondeado y lo guardaba (1000.008 → 1000.01; 1,234e-7 → 0). Ahora usa 15
   cifras y 15 decimales, como `NumProp` (reproducido y comprobado con un programa aparte).
5. [x] Comprobación de actualizaciones por red desactivada por defecto (clave
   `netUpdateCheck`; se activa en Ajustes).
6. [x] El build de plugins ya no se cuelga: los plugins QEMU se omiten mientras falten los
   archivos de preparación de upstream. [ ] Obtener o reconstruir esa preparación (QEMU de
   SimulIDE, ROM con licencia verificada) para STM32/ESP.
7. Migración CMake, luego Qt 6, en cambios pequeños con paridad:
   - [x] Aplicación principal con CMake + Ninja en paralelo a qmake, resultados idénticos
     (ADR 0001).
   - [x] Plugins con CMake, símbolos idénticos a qmake (ADR 0002).
   - [x] Qt 6 con CMake (`-DSIMULIDE_QT_MAJOR=6`), resultados idénticos a Qt 5 (ADR 0003).
   - [x] Prueba manual de la GUI con Qt 6 (propietario, 2026-12-12): funciona.
   - [x] Qt 6 como valor por defecto de CMake (Qt 5 con `-DSIMULIDE_QT_MAJOR=5`).
   - [ ] Retirar qmake, después de la nueva UI (decisión del propietario).

8. Nueva UI (AGENTS §4 «Experiencia de usuario»), un PR por paso y con la suite como red:
   - [x] Paneles acoplables: lienzo central; panel lateral (componentes, bibliotecas,
     archivos) y editor en `QDockWidget`, menú «Panels» para reabrirlos, disposición
     guardada (versionada). Probado en pantalla con Qt 6 por el propietario (2026-12-13).
   - [x] Aspecto moderno (adelantado a petición del propietario): tema oscuro propio por
     defecto y claro opcional (`src/gui/theme/ui.qss` + paletas en `ThemeManager`, clave
     `uiTheme`), lienzo con rejilla de puntos, barra plana con la simulación centrada,
     barra de estado (estado, tiempo simulado, velocidad real), consola en grafito.
   - [x] Iconos de la interfaz: Tabler Icons 3.58.0 (MIT), tintados con el color del tema.
     Los iconos de upstream en `src/icons/mainwindow/` quedan sin usar por la interfaz.
   - [x] Inspector de propiedades acoplado: dock «Properties» bajo el panel de
     componentes; muestra el `PropDialog` del único componente seleccionado. Cerrado desde
     «Panels», las propiedades vuelven a abrirse como ventana. Probado en pantalla con Qt 6
     por el propietario (2026-12-16). «Reset Values» revierte a los valores de la primera apertura del diálogo,
     como en upstream.
   - [x] Traducción al español de las cadenas nuevas de la UI («Editor», «Panels»,
     «Properties», «No component selected», «Speed»), añadidas a mano en
     `simulide_es.ts` sin regenerar el archivo con `lupdate`. El inglés usa el texto fuente.
   - [x] Traducciones sincronizadas (2026-12-16): `lupdate src plugins -ts
     resources/translations/simulide_es.ts` (Qt 5.15 lupdate). Hay que incluir `plugins/`:
     sin él, las cadenas de los plugins (p. ej. las del Z80) se marcan como desaparecidas y
     `lrelease` las descarta. 80 cadenas nuevas; las 115 pendientes, traducidas; cero sin
     traducir. Seis clases sin `Q_OBJECT` traducían con el contexto de su clase base y salían en
     inglés aunque el `.ts` tuviera la traducción (`ComponentList`, `InstallItem`,
     `manCompDialog`, `InoDebugger`, `SdccDebugger`, y `asDebugger`, que usaba «Compiler»):
     ahora llevan `#define tr(str) simulideTr("Clase",str)` como el resto del código.
     Comprobado en tiempo de ejecución: «Manage Shortcuts» → «Administrar Atajos»
     (antes, en inglés). Los demás idiomas no se han sincronizado.
   - [x] Atajos configurables del lienzo (copiar, cortar, pegar, deshacer, rehacer,
     seleccionar todo, eliminar, girar, voltear, nuevo/abrir/guardar y F5): pestaña
     «Shortcuts» en Configuración, guardados en `simulide.ini` (`[shortcuts]`), mismos
     valores por defecto que upstream. Los menús muestran el atajo configurado. Los atajos
     del editor de código y los Alt+tecla de componentes (ya configurables) no cambian.
   - [x] Colocar y mover componentes sin ratón (AGENTS §4): Ctrl+F lleva a la búsqueda de
     componentes; Enter en la búsqueda pasa al primer resultado; Enter en un componente de la
     lista lo coloca en el centro de la vista, seleccionado, con el foco en el lienzo; las
     flechas mueven la selección un paso de rejilla con su paso de deshacer (sin selección
     desplazan la vista, como antes). Los cinco atajos son configurables. Comprobado fuera de
     pantalla con un parche temporal (no incluido) que enviaba las teclas: Resistor-1 en
     (0,0), →→↓ a (16,8), Ctrl+Z a (16,0); búsqueda sin resultados sin efectos.
   - [x] Cables con el teclado: Tab / Mayús+Tab recorren los componentes del lienzo en orden
     de lectura (con el lienzo vacío, Tab sale como siempre); Ctrl+→ / Ctrl+← recorren los
     pines libres del componente seleccionado, con el pin resaltado en azul y su nombre en
     una etiqueta; Enter empieza el cable en ese pin y, tras elegir otro pin, lo cierra con
     el mismo camino que el ratón (`newconnector`/`closeconnector`, un paso de deshacer);
     Esc cancela. Cinco atajos configurables. Comprobado fuera de pantalla con un parche
     temporal (no incluido) sobre dos resistencias sueltas: cable R1:rPin → R2:lPin,
     solo un pin libre después, Esc sin restos, Ctrl+Z/Ctrl+Y quitan y reponen el cable.
     Límites: no se conecta a mitad de un cable (el ratón sí, creando un nodo); con
     componentes en el lienzo, Tab no sale de él (Ctrl+F sí).
   - [x] HiDPI revisado (2026-12-16), sin cambios de código. Con Qt 6, capturas
     `-screenshot` con `QT_QPA_PLATFORM=offscreen` y `QT_SCALE_FACTOR` 1, 1,5 y 2 (ventana
     vacía y `tests/circuits/analog/lm555_monostable_high_1096us.sim2`): lienzo, textos, cables,
     rejilla e iconos nítidos y proporcionados. Qt 6 escala con el `devicePixelRatio` y el
     `fontScale` de upstream queda en 1,0 (DPI lógico 96); los iconos tintados se generan a
     64 px lógicos × DPR. Límites: con Qt 5 no hay escalado automático de Qt (se mantiene el
     `fontScale` de upstream, según el DPI lógico); las imágenes de mapa de bits de algunos
     componentes (placas, pantallas) se amplían sin más detalle; un `fontScale` guardado
     por una versión Qt 5 en una pantalla HiDPI escalaría dos veces con Qt 6 (se corrige en
     Configuración); no probado en pantalla HiDPI real ni con monitores de DPI distinto.
   - [x] Menús contextuales con iconos de Tabler (2026-12-16): cargar/recargar firmware,
     monitores, renombrar, invertir pin, breakpoints, acoplar/desacoplar. Siguen de upstream
     (AGPL-3.0, parte de SimulIDE): el marcador de breakpoint del editor, los cursores de
     enlace, el botón del DIP switch y los 165 iconos de componentes.
   - [x] Componentes favoritos (AGENTS §4): categoría «Favoritos» arriba del panel de
     componentes, con copias que se arrastran al lienzo como las originales; se añaden y
     quitan desde el menú contextual y se guardan en `simulide.ini` (`favoriteComps`), fuera
     de `compList.xml`. Un favorito que ya no está instalado se conserva en la lista sin
     mostrarse. Comprobado con captura fuera de pantalla y configuración temporal.
     Al buscar, las copias de «Favoritos» se ocultan para que cada componente salga una sola
     vez (2026-12-16; antes, «Resistencia» aparecía dos veces). Comprobado fuera de pantalla.
   - [x] Instrumentos acoplables (AGENTS §4): «Expandir» en el osciloscopio y el analizador
     lógico abre su ventana en un dock inferior (uno por instrumento, apilados en pestañas)
     en lugar de un diálogo flotante; cerrar el dock devuelve la pantalla al lienzo, como
     cerraba el diálogo. Sin cambios en la captura ni en el dibujo de señales. Comprobado
     fuera de pantalla con un parche temporal (no incluido) que expandía ambos y cerraba
     el dock del osciloscopio; salida limpia con un instrumento acoplado.
   - [x] Error de circuito visible (AGENTS §4/§7): «Circuit Error» en rojo y fijo en la barra
     de estado, con explicación emergente, mientras `circuitError()` esté activo; antes
     aparecía medio segundo en gris. Comprobado fuera de pantalla con `invalid/floating_node`
     (rojo) y el divisor (verde) mediante un parche temporal que arrancaba la simulación.
   - [x] Salir con la simulación en marcha sin cerrar la ventana (fin de sesión,
     `-screenshot`) daba segfault: `closeEvent` no se ejecuta, y al destruir el circuito
     `stopSim()` escribía en el panel de salida ya destruido. Ahora la simulación se para en
     `QCoreApplication::aboutToQuit`. Comprobado con un parche temporal (no incluido) que
     arrancaba la simulación y salía con `QCoreApplication::exit`: 4/4 fallos antes, 9/9
     salidas limpias después (divisor, contador binario, LM555). Cerrar la ventana ya
     funcionaba. No cubierto: salir con el depurador de firmware en marcha.
   - [x] Auditoría del editor (AGENTS §4, P0), 2026-12-16:
     - Uniones y cruces: el nodo de unión se rellenaba de negro fijo (`m_color`), así que en
       el tema oscuro se veía como un anillo hueco, parecido a un terminal suelto. Ahora es
       un punto macizo del color del cable, de radio 2 (2,3 en buses), mayor que los puntos
       de la animación de corriente (1,6). Los cruces sin conexión no llevan marca, y un cable
       que acaba sobre otro crea siempre un nodo. Comprobado con captura fuera de pantalla en
       el tema oscuro; el tema claro no se ha capturado.
     - Unidades: de 309 propiedades numéricas, las 69 sin unidad son adimensionales
       (ganancia, filas, opacidad, índices). Sin cambios.
     - Nombres de red: se nombran con el componente Túnel (propiedad «Id»). Al pasar el
       ratón por un cable, una descripción emergente muestra su red («Red: MID», o «sin
       nombre») y los pines de componente que la forman (hasta 12). Se calcula en el editor,
       sin simular: cables, nodos y túneles del mismo nombre. Comprobado fuera de pantalla con
       un parche temporal (no incluido) y un divisor cuyo punto medio llega al voltímetro por
       dos túneles «MID»: los cuatro cables de esa red dan la misma lista; las otras dos
       redes salen sin nombre con sus pines. Los buses no se describen.
     - Lista de redes: panel «Redes» (menú de paneles, oculto por defecto, en pestaña con
       «Componentes»): cada red con su nombre (o «(sin nombre)» y su primer pin), el número de
       pines y los pines; pulsar una red selecciona sus cables y pulsar un pin, su componente.
       Se recalcula al mostrarse o al entrar en él. Mismo recorrido que la descripción
       emergente (`Circuit::netOf`/`nets`). Comprobado fuera de pantalla con un parche temporal
       (no incluido): «MID [3]» selecciona sus cuatro cables a ambos lados de los túneles.
   - [x] Logo e icono de la aplicación (2026-12-17): el proyecto se llama Vulkon. Icono (emblema
     sin texto, 512 px, `.ico` y `.icns` para qmake) en la ventana, «Acerca de» y el lanzador
     `.desktop`; título de ventana «Vulkon 2.1.0-RC1»; «Acerca de» mantiene autor y web de
     SimulIDE. Logo del propietario, CC BY-SA 4.0. No cambian el binario `simulide`, la carpeta
     de configuración ni los formatos (decisión del propietario: solo lo visible por ahora).
     El logo solo existe en raster (1254 px): falta una versión vectorial.

## F2 / F3
- [x] Comparación con ngspice, primer paso (2026-12-17): `tests/tools/spice_compare.py`
  ejecuta en ngspice 44.2 los circuitos de referencia de componentes básicos y los compara
  con sus valores esperados: 9 de 9 coinciden (ver `tests/circuits/README.md`). No cambia el
  motor. Siguiente: componentes que falten (interruptor, fuente de corriente, medidores) y,
  aparte, el contrato del backend SPICE de AGENTS §4.
Según AGENTS.md (ngspice como adaptador separado, MCU adicionales, KiCad, API/MCP).

Adelantado por decisión del propietario (2026-12-16, ADR 0006, rama `eda-import`):
- [x] Importar bibliotecas de símbolos de KiCad (`.kicad_sym`, KiCad 6+) como `.package`
  sin modelo eléctrico: menú contextual del lienzo «Import KiCad Symbols...» y
  `simulide -importsym <lib> <carpeta>`. Prueba `tests/run_interop_tests.sh` (biblioteca
  escrita para el proyecto, salida revisada a mano, sin sobrescritura, entrada rota).
  Comprobado con dos bibliotecas reales de KiCad 9 y su dibujo en SimulIDE fuera de
  pantalla. Límites: el cuerpo es una caja (triángulos y arcos no se dibujan); sin
  estilo De Morgan; los campos `Sim.*` (SPICE) no se leen todavía.
- [x] Eagle (`.lbr`, XML): un paquete por *device set* (o por puerta), números de pin
  desde los pads del primer dispositivo, cuerpo con los cables y rectángulos de la capa 94.
  Mismo menú, ahora «Import Symbol Library...», y la misma opción `-importsym`. Prueba con
  dos bibliotecas escritas para el proyecto (13/13 en `run_interop_tests.sh`). No probado
  con bibliotecas reales de Eagle (no hay ninguna en esta máquina).
- [x] EasyEDA Standard (`.json`, un símbolo por archivo): dirección de los pines desde su
  trazo, cuerpo con `R`/`PL`/`PG`. Prueba con dos símbolos escritos para el proyecto
  (18/18 en `run_interop_tests.sh`). No probado con símbolos reales exportados de EasyEDA.
- [ ] EasyEDA Pro (`.esym`) y componentes `LIB~` dentro de esquemáticos de EasyEDA.
- [ ] Guardar los campos `Sim.*` para el adaptador ngspice.

## Riesgos registrados
- Motor acoplado a UI y singletons → cualquier refactor sin harness es ciego.
- `-Ofast` está anulado por el `-O2` de qmake; si se elimina ese `-O2`, entraría fast-math y ocultaría NaN/Inf.
- Concurrencia GUI/solver sin sincronización formal.
