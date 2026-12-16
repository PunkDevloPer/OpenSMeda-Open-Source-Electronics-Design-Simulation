# Hoja de ruta: colocación y enrutamiento PCB

Fecha de auditoría inicial: 2026-12-16. Objetivo: motor independiente, verificable sin GUI e integrable en OpenSMeda, sin copiar código ni interfaz de Proteus. Esta hoja es un plan, no una declaración de funciones ya implementadas.

## Línea base y alcance de la auditoría

- Repositorio OpenSMeda: rama `f1-ui-docks`, HEAD `2c0f229f136c124780aefe04c4d9a69c44150eb7`; upstream registrado en `docs/ARCHITECTURE.md`: SimulIDE-dev `582f3159090757c2ab9b10365dd6ac5738570b4b`. No se declararon submódulos en `git submodule status`. Había modificaciones locales preexistentes en UI, documentación y `.gitignore`; se conservan.
- `src/simulator/` contiene el solver eléctrico; `src/components/`, los modelos de componentes; `src/gui/circuitwidget/`, el editor esquemático. La representación actual y el motor de simulación están acoplados parcialmente a Qt y a objetos de interfaz: ver `docs/ARCHITECTURE.md`. La lectura y guardado de esquemas usa `.sim1/.sim2`; no se ha verificado un formato PCB propio.
- Búsqueda en `src`, `plugins` y `CMakeLists.txt` de `autorout`, `auto.?plac`, `printed circuit board`, `kicad` y `pcbnew`: sin coincidencias. Esta búsqueda no demuestra que ningún algoritmo reutilizable pueda existir bajo otro nombre; sí indica que no se ha identificado un autorouter de PCB para auditar en OpenSMeda. La auditoría ha sido dirigida a la integración PCB; el análisis completo de cada archivo y plugin queda pendiente.
- Compilación existente: `cmake --build build_qt6 -j 4` terminó correctamente. `tests/run_circuit_tests.sh build_qt6/executables/SimulIDE_2.1.0-RC1/simulide` terminó con éxito: seis grupos positivos, seis controles negativos y prueba de fallo de disco lleno. Es un build incremental sobre el árbol modificado, no un build limpio. El detalle histórico y limitaciones de MCU están en `docs/BASELINE.md`.
- CMake usa C++17 con Qt 6 o C++11 con Qt 5, Widgets, Core, SVG, XML, Concurrent, SerialPort, Multimedia, Network y zlib; qmake se conserva. `COPYING` y `LICENSE` contienen AGPL-3.0; la variante de algunos avisos upstream y el inventario de recursos siguen pendientes en `docs/THIRD_PARTY.md`. No se han añadido dependencias.

## Prototipo externo OpenSMRoute: reutilización y riesgos

En el directorio independiente `OpenSMRoute` hay un prototipo **Rust**, no integrado en OpenSMeda: A* ortogonal determinista en cuadrícula, dos capas, obstáculos rectangulares conservadores, reglas maker, CSV y un adaptador experimental Python `pcbnew`/KiCad 9. El binario interno `route_grid` recibe una conexión por proceso; el adaptador forma una cadena de pads por red y escribe una copia de placa. El lote Rust de conexiones y el adaptador implementan dos planificadores distintos.

Se pueden reutilizar **como referencias y casos de prueba** el desempate determinista, la validación de segmentos y vías, y el ejemplo KiCad; no copiar ni enlazar automáticamente el prototipo. Su manifiesto declara `MIT OR Apache-2.0`, mientras el proyecto solicita C++/Qt y AGPL-3.0; verificar autoría, avisos y compatibilidad exacta antes de trasladar cualquier código. `AGENTS.md` desaconseja introducir Rust sin ADR, justificación y pruebas. Una traducción o integración solo se decidirá tras evaluar alternativas y paridad.

Limitaciones/riesgos observados en el prototipo, sin afirmar una auditoría exhaustiva:

1. El adaptador solo acepta placas rectangulares de dos capas, sin pistas, zonas o keepouts existentes, y con pads alineados a 0,25 mm; no incorpora reglas de proyecto/netclass ni analiza todas las geometrías de fabricación.
2. Exporta sin DRC final obligatorio: el usuario debe verificar manualmente. El éxito de A* no demuestra conectividad completa o cumplimiento físico.
3. Las redes multipin se conectan por pares en orden de referencia, no mediante grupos conectados o MST; no hay rip-up, reorganización ni búsqueda sobre pistas existentes.
4. A* solo se mueve en cuatro direcciones, sin 45°, costes de giro, diagnóstico de causa, cancelación ni límites de tiempo/memoria. Obstáculos se consultan linealmente; el coste aumenta con el número de celdas y objetos.
5. No hay un modelo de placa independiente: pads/PCB están principalmente en `pcbnew`, el motor recibe puntos y rectángulos y la configuración física está duplicada en Python y Rust. No se verifica simetría de reglas entre ambos.
6. Se rechazan algunas geometrías no soportadas, pero no se ha demostrado una cobertura completa de clases de objetos y restricciones KiCad. No tratar su salida como lista para fabricar.
7. Cobertura existente: pruebas pequeñas de A*, dos capas y un ejemplo con DRC KiCad; no hay evaluación de carga, placas reales, placer, comparativa FreeRouting ni certificación de reglas.

## Dependencias geométricas candidatas (evaluación inicial; ninguna seleccionada)

- [Clipper2](https://github.com/AngusJohnson/Clipper2): recorte y desplazamiento de polígonos, API C++ y coordenadas enteras; comprobar versión y avisos, precisión, agujeros, uniones y rendimiento. Su licencia declarada es Boost Software License 1.0 en su distribución; confirmar en la versión concreta antes de incorporarla.
- [Boost.Geometry R-tree](https://github.com/boostorg/geometry/blob/develop/include/boost/geometry/index/rtree.hpp): índice espacial y operaciones geométricas; Boost Software License. Evaluar robustez, formatos y coste de compilación frente a las geometrías necesarias.
- [CGAL](https://www.cgal.org/license.html): algoritmos geométricos extensos; la licencia depende del paquete (GPL-3.0+ o LGPL-3.0+, con opción comercial). Verificar cada módulo concreto, obligaciones y distribución antes de seleccionarlo; disponibilidad de una licencia comercial no obliga a usarla.

Criterios de elección: exactitud en casos degenerados y coordenadas enteras, capacidades para PCB, compatibilidad de licencia, mantenimiento, empaquetado Debian y benchmark reproducible. Una ADR documentará la versión, alternativas y reversión. No utilizar fuentes o recursos propietarios.

## Fases y criterios de aceptación

Cada fase requiere pruebas automatizadas y compilación antes de cerrar. Los módulos son límites conceptuales; sus rutas físicas y su integración con el proyecto se decidirán tras validar el modelo y el build. El trabajo PCB no debe romper esquemas ni simulación.

### R0 — Auditoría ampliada y arquitectura [en curso]

- Inventariar rutas reales de red, pines, componentes, persistencia, plugins y extensiones UI; distinguir esquemático de PCB. Verificar licencia de archivos y dependencias que se reutilicen.
- Analizar limitaciones del prototipo con regresiones reproducibles; decidir mediante ADR C++ headless y si se aprovechan casos Rust, se adapta el proceso o se reimplementa una pieza. No reescribir todo por defecto.
- Diseñar datos y unidad física, serialización, límites, DRC y protocolos; comparar Clipper2, Boost.Geometry y CGAL y registrar licencias de versiones seleccionadas.
- **Aceptación:** línea base reproducible en build limpio, suite previa sin regresiones, auditoría de cada componente afectado, ADR y lista de riesgos. No reclamar análisis completo de todo el repositorio hasta realizarlo.

### R1 — PCB Core, Geometry y reglas básicas

- Inicio: geometría de rectángulos y segmentos en nanómetros y margen de pistas con pruebas headless. No incluye geometrías complejas ni modelo de placa completo. Decisión: `docs/adr/0005-pcb-grid-geometry.md`.

- Modelo headless de placa, stack, redes, pads, pistas, vías y componentes; coordenadas físicas enteras, identificadores estables y objetos bloqueados. Separar esquema y PCB con mapeo explícito de pines.
- Colisiones y distancias para segmentos completos, pads, vías, contornos con huecos y keepouts; tolerancias y comparaciones exactas conservadoras; índice espacial tras pruebas de corrección.
- Reglas duras y preferencias por red/capa/objeto, fabricación y bordes, sin atribución normativa no verificada.
- **Aceptación:** pruebas de geometría degenerada, precisión, escala, reglas y serialización; fallar de forma explícita ante elementos no soportados.

### R2 — Connectivity, DRC y CLI

- Inicio: biblioteca C++ `pcb_connectivity` agrupa terminales de entrada explícita; prueba headless en CTest. Un adaptador headless de lectura extrae una netlist experimental desde un subconjunto estricto `.sim2` (resistencias, condensadores, inductores, nodos, túneles con nombre que no sean buses y cables); no está conectado a la GUI, al modelo de pads ni al router. Decisión y límites: `docs/adr/0004-pcb-connectivity.md`.

- Grafo eléctrico independiente: grupos conectados por cobre, netlist, pads THT/SMD y cortos. DRC separado que impida publicar soluciones inválidas, con diagnósticos por objeto y regla.
- CLI headless con entrada/salida versionada, límites y resultados reproducibles; conservar archivos de entrada y respetar bloqueos. Exportación JSON de diagnósticos.
- **Aceptación:** tests de continuidad, cortocircuito y DRC antes y después de guardar/reabrir; controles negativos y errores sin alterar el original.

### R3 — AutoRouter inicial de dos capas

- Inicio previo: A* de una sola capa y ocho direcciones sobre geometría rectangular conservadora, con límite de celdas y pruebas. Sigue pendiente conectar pads, redes, vías y dos capas.

- A* con tramos de 45°, clearance de segmentos y vías, costes de distancia, giro, vía y preferencia de capa; coste y desempates documentados. Separar reglas duras de preferencias.
- Multipin con MST y grupos conectados, reutilización de cobre propio, conexión a segmentos y prioridad configurable. Cancelación y límites de memoria/tiempo/pasos; diagnóstico distingue agotamiento de imposibilidad demostrada.
- **Aceptación:** casos de dos pads, obstáculos, dos capas y multipin, DRC y conectividad sin errores en los casos exitosos; repetibilidad y pruebas de contorno.

### R4 — Planificación y optimización

**Conflict reduction:** mantener una solución válida como referencia y un estado de trabajo separado. Para cada conexión bloqueada, identificar obstáculos y rutas responsables, guardar el estado, retirar solo rutas desbloqueadas y reintentar. Comparar soluciones mediante métricas explícitas y restaurar el estado anterior si no mejora. Registrar conflictos recurrentes y limitar pasadas, tiempo y memoria para evitar oscilaciones. Un conflicto provisional nunca se exporta como solución válida; siempre volver a ejecutar conectividad y DRC antes de aceptar cambios.

- Rip-up/reroute reversible, bloqueos manuales, presupuesto, detección de estancamiento y conservación de la mejor solución válida; optimización de vías, longitud y segmentos con DRC posterior.
- **Aceptación:** regresiones donde el orden simple falla y el planificador mejora sin tocar elementos bloqueados ni publicar conflictos; restauración al cancelar.

### R5 — Interoperabilidad y medición

- Definir mapeo de componentes/redes con esquema, formatos KiCad soportados y round-trip; evaluar DSN/SES y FreeRouting sin depender de datos de terceros no autorizados.
- Corpus con NE555, ATmega328P, ESP32, alimentación y SMD fino de procedencia verificable. Medir finalización, DRC, cortos, longitud, vías, tiempo, memoria y determinismo; comparar con FreeRouting usando restricciones equivalentes.
- **Aceptación:** entrada/salida sin pérdida para subconjunto documentado, DRC independiente y métricas repetibles. Añadir multicapa por etapas.

### R6 — AutoPlacer e integración iterativa

- Grafo y restricciones explícitas, componentes fijos, regiones, orientaciones y geometría; simulated annealing con semilla y legalización, costes de HPWL/congestión y preservación de mejor solución válida.
- Iterar colocación, estimación de congestión y enrutamiento con presupuestos y cancelación.
- **Aceptación:** sin solapamientos ni violaciones de restricciones, bloqueos intactos y misma salida con misma semilla; benchmarks cuantitativos.

### R7 — GUI y estrategias avanzadas

**Shape-based routing:** una vez validado el trazado básico, evaluar una estrategia que busque corredores del espacio libre a partir de la geometría real de cobre, vías, contornos y keepouts. Comparar grafos de visibilidad, triangulación restringida y descomposición del espacio libre frente a la cuadrícula en un corpus común. La interfaz de estrategia se extraerá cuando existan implementaciones y necesidades reales; todas deberán compartir las mismas reglas duras, comprobación de segmentos y validación DRC. No se presupone que una descripción pública identifique el algoritmo interno de Proteus.

- Qt fuera del núcleo: ejecución en worker, progreso, cancelación transaccional, selección y visualización DRC/congestión. No copiar el aspecto comercial de Proteus.
- Evaluar interfaces de estrategias, visibility graph, triangulación y corredores; optimizaciones de fanout, pares diferenciales y longitud solo con validación posterior. API/MCP y sugerencias de IA sujetas a verificador determinista.
- **Aceptación:** UI receptiva, sin cambios parciales al cancelar, operaciones reversibles y pruebas headless/UI.

## Puertas de calidad

Una salida «válida» requiere conectividad y DRC sobre el resultado final, además de reglas aplicables explícitas; no significa certificación. La falta de ruta en un algoritmo heurístico o el agotamiento de recursos no demuestra que una solución no exista. No prometer resultados competitivos ni paridad con Proteus hasta medirlos en un corpus comparable.
