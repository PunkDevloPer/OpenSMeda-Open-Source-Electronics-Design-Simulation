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
| 2026-12-13 | `src/gui/thememanager.{h,cpp}`, `src/gui/theme/ui.qss` (nuevo), `src/application.qrc`, `circuit.cpp`, `circuitwidget.{h,cpp}`, `mainwindow.{h,cpp}`, `infowidget.{h,cpp,ui}`, `currentwidget.ui`, `outpaneltext.cpp` | Aspecto moderno: tema oscuro propio por defecto (clave `uiTheme`) y claro, hoja de estilo con marcadores de color, rejilla de puntos, barra plana con la simulación centrada, barra de estado, sin paletas fijas en los paneles de información |
| 2026-12-13 | `resources/icons/tabler/` (nuevo), `src/application.qrc`, `src/gui/thememanager.cpp`, `docs/THIRD_PARTY.md` | Iconos de la interfaz de Tabler Icons (MIT) en los mismos alias; los monocromos se tiñen con el color del tema a 64 px en lugar de invertirse |
| 2026-12-13 | `src/main.cpp` | Opción `-screenshot <png>`: guarda una imagen de la ventana y sale |
| 2026-12-13 | `src/mainwindow.{h,cpp}`, `src/gui/circuitwidget/circuitwidget.{h,cpp}` | Paneles acoplables: lienzo central, panel lateral y editor en `QDockWidget`, menú «Panels», disposición guardada con versión |
| 2026-12-16 | `src/mainwindow.{h,cpp}`, `src/components/component.{h,cpp}`, `src/gui/circuitwidget/circuit.cpp`, `src/gui/properties/propdialog.{h,cpp}` | Dock «Properties»: el `PropDialog` del componente seleccionado se incrusta en él; `slotProperties()` pasa a público; Esc no oculta el diálogo incrustado |
| 2026-12-13 | `src/simulator/simulator.cpp`, `src/gui/circuitwidget/updatable.cpp`, `src/components/connectors/socket.cpp` | `Simulator::self()` pasa a nulo al destruirse y los destructores que lo usan lo comprueban: cierre con violación de segmento intermitente (upstream) |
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
| 2026-12-16 | `src/gui/shortcuts.{h,cpp}` (nuevo), `src/gui/circuitwidget/{circuit,circuitview,circuitwidget}.cpp`, `src/components/component.cpp`, `src/mainwindow.cpp`, `src/gui/appdialogs/appdialog.cpp` | Atajos del lienzo configurables: tabla de comandos con los valores de upstream por defecto, pestaña de edición en Configuración y textos de menú con el atajo actual |
| 2026-12-16 | `src/gui/properties/{dspinbox.cpp,numval.cpp,numval.ui}` | El editor numérico de propiedades muestra y escribe 15 cifras significativas con 15 decimales; antes redondeaba a 6 y lo guardaba al perder el foco |
| 2026-12-16 | `resources/icons/tabler/` (9 SVG), `src/application.qrc`, `src/components/{connectors/tunnel,meters/probe,micro/sdcard,subcircuits/shield}.cpp`, `src/gui/circuitwidget/iopin.cpp`, `src/gui/editorwidget/codeeditor.cpp` | Iconos de Tabler en los menús contextuales que aún usaban los de upstream (firmware, monitor, renombrar, invertir pin, breakpoints, acoplar); los alias `.png` pasan a `.svg` para que se generen a 64 px |
| 2026-12-16 | `src/gui/componentlist/{componentlist.{h,cpp},managecomps.cpp,treeitem.h}`, `resources/translations/simulide_es.ts` | Categoría de componentes favoritos, gestionada desde el menú contextual y guardada en `favoriteComps`; el diálogo de atajos la omite |
| 2026-12-16 | `src/mainwindow.{h,cpp}`, `src/components/meters/{oscope,logicanalizer}.cpp`, `src/gui/dataplotwidget/{oscwidget,lawidget}.h` | La ventana expandida del osciloscopio y del analizador lógico se muestra en un dock inferior (`showInstrument`/`hideInstrument`); Esc ya no la oculta dentro del dock |
| 2026-12-16 | `src/gui/thememanager.cpp`, llamadas a `:/open.png` y `:/save.png` (explorador de archivos, tabla de RAM, memorias, `Function`) | Esos alias nunca existieron en los recursos de upstream: pasan a `:/open.svg`/`:/save.svg` (Tabler); `ThemeManager::icon()` devuelve un icono vacío si no encuentra la imagen en lugar de pintar sobre ella (avisos de QPainter) |
| 2026-12-16 | `src/simulator/simulator.{h,cpp}`, `src/gui/circuitwidget/circuitwidget.cpp` | Con `circuitError()` activo, la barra de estado muestra «Circuit Error» en rojo con una explicación emergente hasta que se detiene la simulación (antes, «Probably Circuit Error» en gris durante medio segundo); avisos traducibles. Sin cambios en los cálculos |
| 2026-12-16 | `src/gui/circuitwidget/circuitwidget.cpp` | Parar la simulación en `aboutToQuit`: salir sin cerrar la ventana con la simulación en marcha daba segfault (`stopSim` escribía en el panel de salida ya destruido) |
| 2026-12-16 | `src/gui/shortcuts.cpp`, `src/gui/circuitwidget/circuit.{h,cpp}`, `src/gui/circuitwidget/circuitview.{h,cpp}`, `src/gui/componentlist/componentlist.{h,cpp}`, `src/mainwindow.cpp`, `resources/translations/simulide_es.ts` | Navegación por teclado: Ctrl+F a la búsqueda, Enter para colocar un componente, flechas para mover la selección con deshacer |
| 2026-12-16 | `src/components/node.cpp` | Punto de unión macizo del color del cable (antes, relleno negro fijo: anillo hueco en el tema oscuro) |
| 2026-12-16 | `src/gui/circuitwidget/connectorline.{h,cpp}`, `resources/translations/simulide_es.ts` | Descripción emergente de los cables: nombre de la red (túneles) y pines de componente que la forman |
| 2026-12-16 | `src/gui/circuitwidget/circuit.{h,cpp}`, `src/gui/circuitwidget/pin.{h,cpp}`, `src/gui/shortcuts.cpp`, `resources/translations/simulide_es.ts` | Cables con el teclado: Tab para elegir componente, Ctrl+flechas para elegir pin libre, Enter para empezar y cerrar el cable |
| 2026-12-16 | `src/gui/netspanel.{h,cpp}` (nuevos), `src/gui/circuitwidget/circuit.{h,cpp}`, `src/gui/circuitwidget/connectorline.cpp`, `src/mainwindow.cpp`, `resources/translations/simulide_es.ts` | Panel «Redes»: lista de redes con sus pines y selección en el lienzo; recorrido de red común en `Circuit::netOf` |
| 2026-12-16 | `src/gui/componentlist/{componentlist,installitem,managecomps}.cpp`, `src/gui/editorwidget/debuggers/{inodebugger,sdccdebugger,asdebugger}.cpp` | Contexto de traducción correcto en seis clases sin `Q_OBJECT` (salían en inglés) |
| 2026-12-16 | `resources/translations/simulide_es.ts` | Sincronizado con `lupdate src plugins`; 115 cadenas pendientes traducidas |
| 2026-12-16 | `src/gui/componentlist/componentlist.cpp` | La búsqueda no muestra dos veces los componentes favoritos |
| 2026-12-16 | `ROADMAP_ROUTING.md` (nuevo) | Auditoría inicial dirigida al autorouter, límites del prototipo externo y fases PCB con criterios de aceptación; no se ha modificado el motor |
| 2026-12-16 | `pcb/connectivity.{h,cpp}`, `tests/pcb/connectivity_test.cpp`, `CMakeLists.txt`, `docs/adr/0004-pcb-connectivity.md` | Núcleo C++ independiente para agrupar terminales conectados, prueba headless y decisión de integración inicial; sin cambios en la simulación ni en formatos |
| 2026-12-16 | `ROADMAP_ROUTING.md` | Precisadas las fases de enrutamiento geométrico y reducción multipasada de conflictos, con validación y restauración de estados |
| 2026-12-16 | `pcb/sim2_netlist.{h,cpp}`, `pcb/netlist_cli.cpp`, `tests/pcb/`, `CMakeLists.txt`, `docs/adr/0004-pcb-connectivity.md` | Adaptador headless de lectura de un subconjunto estricto `.sim2` a conectividad PCB; rechaza elementos no compatibles y emite JSON experimental |
| 2026-12-16 | `pcb/sim2_netlist.{h,cpp}`, `tests/pcb/sim2_netlist_test.cpp`, `docs/adr/0004-pcb-connectivity.md`, `ROADMAP_ROUTING.md` | La extracción une túneles no bus con el mismo nombre; rechaza túneles sin nombre y buses |
| 2026-12-16 | `pcb/sim2_netlist.{h,cpp}`, `tests/pcb/sim2_netlist_test.cpp`, `docs/adr/0004-pcb-connectivity.md`, `ROADMAP_ROUTING.md` | Extracción de pines externos para condensadores e inductores, con prueba de redes separadas; los símbolos de masa siguen rechazados |
| 2026-12-16 | `pcb/geometry.{h,cpp}`, `pcb/grid_router.{h,cpp}`, `tests/pcb/geometry_router_test.cpp`, `CMakeLists.txt`, `docs/adr/0005-pcb-grid-geometry.md`, `ROADMAP_ROUTING.md` | Geometría rectangular conservadora y A* inicial de una capa y ocho direcciones, con límite de celdas y pruebas headless |
| 2026-12-17 | `tests/tools/spice_compare.py`, `tests/circuits/README.md` | Comparación de los circuitos de referencia con ngspice |
