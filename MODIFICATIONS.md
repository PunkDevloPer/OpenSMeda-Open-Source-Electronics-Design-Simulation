# Modificaciones respecto a upstream

Aviso exigido por la AGPL-3.0 §5(a). Base: SimulIDE-dev
`582f3159090757c2ab9b10365dd6ac5738570b4b` (https://github.com/Arcachofo/SimulIDE-dev).
El copyright y las licencias originales de cada fichero se mantienen.

| Fecha | Fichero | Cambio |
|---|---|---|
| 2026-12-12 | `SimulIDE.pri` | Rutas de `runLrelease` entre comillas: el build ya no falla si la ruta del repositorio contiene espacios |
| 2026-12-12 | `src/components/other/testunit.cpp` | Corregida la condición invertida: la TestUnit informa de su resultado durante un lote `-test` |
| 2026-12-12 | `src/gui/testing/batchtest.{h,cpp}` | El lote recorre todos los circuitos; cuenta como fallo un circuito sin unidades de prueba o que supera 30 s; sale con 0 (todo pasa), 1 (algún fallo) o 2 (carpeta vacía o inexistente) |
| 2026-12-12 | `src/components/other/analogtest.{h,cpp}` (nuevo) | Unidad de prueba analógica para `-test`: tensión de un nodo en un instante, con tolerancia absoluta |
| 2026-12-12 | `src/components/other/analogtest.cpp` | Imprime el valor esperado con 9 cifras significativas |
| 2026-12-12 | `src/simulator/{simulator.h,simulator.cpp,circmatrix.cpp,e-node.h}` | Diagnóstico `circuitError()`: pivote (casi) nulo en la LU o nodo aislado sin admitancia → indicador persistente y aviso "Probably Circuit Error". Sin cambios en los cálculos |
| 2026-12-12 | `src/gui/testing/batchtest.{h,cpp}` | Un circuito falla si `circuitError()` no coincide con lo declarado (`expectCircError`) |
| 2026-12-12 | `src/components/other/analogtest.{h,cpp}` | Propiedad `ExpectError`: pasa solo si el circuito produce el diagnóstico |
| 2026-12-12 | `CMakeLists.txt` | Qt 6 como valor por defecto de CMake |
| 2026-12-12 | `CMakeLists.txt`, `plugins/CMakeLists.txt`, `compiler.{h,cpp}` y depuradores, `audio_out.{h,cpp}`, `setCodec` en 6 archivos, includes, `docs/adr/0003-qt6.md` | Compilación con Qt 6 manteniendo Qt 5 |
| 2026-12-12 | `plugins/CMakeLists.txt` (nuevo), `CMakeLists.txt`, `docs/adr/0002-cmake-plugins.md` | Plugins con CMake, en paralelo a qmake |
| 2026-12-12 | `CMakeLists.txt` (nuevo), `docs/adr/0001-cmake-build.md` | Build de la aplicación con CMake + Ninja, en paralelo a qmake |
| 2026-12-12 | `plugins/{stm32,espressif}/*.pro`, `plugins/{stm32,espressif}/build.sh`, `plugins/build_plugins.sh` | El `.qrc` de QEMU solo se incluye si existe (antes: bucle infinito de qmake); los plugins QEMU se omiten (exit 77) si faltan los archivos preparados |
| 2026-12-12 | `src/mainwindow.cpp` | Comprobación de actualizaciones al arrancar desactivada por defecto; nueva clave `netUpdateCheck` (la antigua `autoUpdt` se guardaba siempre a 1) |
| 2026-12-12 | `src/gui/circuitwidget/circuit.cpp`, `src/components/other/subpackage.cpp`, `src/gui/editorwidget/editorwidget.cpp` | Guardado atómico con `QSaveFile` y detección de errores de escritura; en modo lote el error va al log |
| 2026-12-12 | `src/gui/properties/numprop.cpp` | Propiedades numéricas guardadas con 15 cifras significativas (antes 6: perdía precisión) |
| 2026-12-12 | `src/gui/testing/batchtest.cpp` | Cada circuito se guarda, se reabre y se prueba sobre la copia |
| 2026-12-12 | `src/components/logic/dac.{h,cpp}` | Salida retardada con la cola de `IoComponent`: ya no pierde transiciones cuando la entrada cambia más rápido que el retardo |
| 2026-12-12 | `src/simulator/simulator.{h,cpp}` | Contador `droppedEvents()` de eventos repetidos descartados; se imprime al parar. El aviso interno de evento repetido ya no tapa un aviso pendiente para el usuario |
| 2026-12-12 | `src/gui/testing/batchtest.{h,cpp}`, `src/components/other/analogtest.{h,cpp}` | `ExpectDropped`; los diagnósticos se toman en el instante de la medida |
| 2026-12-12 | `src/simulator/e-node.{h,cpp}` | `checkSources()`: fuentes ideales (≥ 1e6 S a masa) con tensiones distintas en un nodo → `circuitError()`. Sin cambios en los cálculos |
| 2026-12-12 | `src/gui/componentlist/itemlibrary.cpp` | Registra `AnalogTest` en la categoría Other |
| 2026-12-12 | `src/gui/circuitwidget/circuit.cpp` | `~Circuit` llama a `clearCircuit()` antes de destruir el simulador y `clearCircuit()` vacía sus listas: elimina el segfault al salir con un circuito cargado (salida `-nogui`) |
| 2026-12-16 | `ROADMAP_ROUTING.md` (nuevo) | Auditoría inicial dirigida al autorouter, límites del prototipo externo y fases PCB con criterios de aceptación; no se ha modificado el motor |
| 2026-12-16 | `pcb/connectivity.{h,cpp}`, `tests/pcb/connectivity_test.cpp`, `CMakeLists.txt`, `docs/adr/0004-pcb-connectivity.md` | Núcleo C++ independiente para agrupar terminales conectados, prueba headless y decisión de integración inicial; sin cambios en la simulación ni en formatos |
| 2026-12-16 | `ROADMAP_ROUTING.md` | Precisadas las fases de enrutamiento geométrico y reducción multipasada de conflictos, con validación y restauración de estados |
| 2026-12-16 | `pcb/sim2_netlist.{h,cpp}`, `pcb/netlist_cli.cpp`, `tests/pcb/`, `CMakeLists.txt`, `docs/adr/0004-pcb-connectivity.md` | Adaptador headless de lectura de un subconjunto estricto `.sim2` a conectividad PCB; rechaza elementos no compatibles y emite JSON experimental |
| 2026-12-16 | `pcb/sim2_netlist.{h,cpp}`, `tests/pcb/sim2_netlist_test.cpp`, `docs/adr/0004-pcb-connectivity.md`, `ROADMAP_ROUTING.md` | La extracción une túneles no bus con el mismo nombre; rechaza túneles sin nombre y buses |
| 2026-12-16 | `pcb/sim2_netlist.{h,cpp}`, `tests/pcb/sim2_netlist_test.cpp`, `docs/adr/0004-pcb-connectivity.md`, `ROADMAP_ROUTING.md` | Extracción de pines externos para condensadores e inductores, con prueba de redes separadas; los símbolos de masa siguen rechazados |
| 2026-12-16 | `pcb/geometry.{h,cpp}`, `pcb/grid_router.{h,cpp}`, `tests/pcb/geometry_router_test.cpp`, `CMakeLists.txt`, `docs/adr/0005-pcb-grid-geometry.md`, `ROADMAP_ROUTING.md` | Geometría rectangular conservadora y A* inicial de una capa y ocho direcciones, con límite de celdas y pruebas headless |
