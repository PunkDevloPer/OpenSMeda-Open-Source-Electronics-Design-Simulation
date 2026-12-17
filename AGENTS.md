# AGENTS.md — Simulador electrónico libre para Linux

## 1. Misión y alcance

Desarrollar un entorno EDA libre, modular y nativo de Linux que permita diseñar esquemáticos, simular circuitos analógicos y digitales, ejecutar firmware de microcontroladores y medir señales con instrumentos virtuales. A largo plazo, incorporar un flujo de diseño de PCB interoperable con KiCad.

El proyecto parte de SimulIDE, no de un clon de código o interfaz de Proteus. La experiencia debe ser fluida, profesional y visualmente propia. El nombre definitivo es Vulkon (decisión del propietario, 2026-12-17; antes OpenSMEDA); no inventar otras marcas ni asumir que se poseen derechos sobre marcas ajenas.

- Plataforma prioritaria: Debian 13 (x86_64). Windows como objetivo posterior; no sacrificar portabilidad innecesariamente.
- Software libre desde el primer día, con licencia AGPL-3.0 respetando la variante exacta de los avisos upstream.
- Desarrollar primero un simulador fiable; la PCB, los agentes de IA y las funciones avanzadas llegan por etapas.
- No introducir Electron, dependencias obligatorias de nube, telemetría por defecto ni servicios de pago para la funcionalidad local.

## 2. Base tecnológica y licencias

Repositorio upstream de referencia: https://github.com/Arcachofo/SimulIDE-dev
Documentación upstream: https://simulide.com/p/source-code/

El repositorio oficial de desarrollo declara AGPL-3.0. No confundirlo con el fork comunitario GPL-3.0. Antes de modificar, verificar el commit, la licencia exacta, los avisos por archivo, los recursos gráficos y las dependencias incorporadas.

- Conservar historial, créditos, copyright, COPYING y avisos de modificaciones.
- Mantener la licencia del trabajo derivado compatible con la de upstream; no relicenciar código ajeno como propio.
- Cumplir las obligaciones de disponibilidad del código fuente correspondiente al distribuir binarios y, si se ofrece una versión modificada interactiva por red, a sus usuarios remotos.
- Revisar licencias y procedencia de modelos SPICE, firmware, símbolos, huellas, iconos y bibliotecas antes de redistribuirlos. La disponibilidad pública no constituye por sí sola permiso de redistribución.
- Registrar inventario de terceros y licencias en THIRD_PARTY.md o equivalente.
- No incorporar bibliotecas, esquemáticos, recursos ni código propietario extraído de Proteus. Utilizar componentes originales o con licencia verificable.

## 3. Arquitectura objetivo

### Stack

| Área | Decisión |
|---|---|
| Núcleo | C++ existente de SimulIDE; C++20 como objetivo gradual |
| UI | Qt Widgets / Qt 6, preservando inicialmente la versión Qt que compile upstream |
| Construcción | qmake inicialmente si corresponde; migración gradual a CMake + Ninja |
| Motor principal | Motor analógico/digital nativo de SimulIDE, inicialmente sin alterar su matemática |
| SPICE avanzado | Evaluar ngspice mediante adaptador separado |
| MCU | Mantener emuladores upstream operativos; evaluar simavr/gpsim según soporte real |
| Automatización | API versionada, clientes Python y MCP en fases posteriores |
| Pruebas | Framework existente o Qt Test/GoogleTest según módulo |
| Distribución | Paquete DEB, AppImage y/o Flatpak (por fases) |

No introducir Rust ni reescribir el núcleo por preferencia estética. Una desviación técnica de esta tabla requiere justificación, prueba y registro mediante ADR.

### Límites conceptuales

Las rutas reales se determinarán en la auditoría; no crear carpetas paralelas ni mover masivamente el código sin necesidad.

- Core: componentes, topología eléctrica, estado y tiempo de simulación.
- Schematic: grafo de componentes, pines, redes, conexiones, propiedades y persistencia.
- Simulation: coordinación, eventos, backend analógico, backend digital y adaptadores MCU.
- Models: registro de componentes, parámetros, símbolos y modelos eléctricos.
- Instruments: captura y presentación de señales, sin modificar inadvertidamente el circuito.
- UI: edición, selección, renderizado, ventanas, accesibilidad y comandos de usuario.
- Interop: exportación/importación, SPICE y KiCad.
- Automation: operaciones programáticas sobre el mismo modelo de datos que utiliza la UI.

La lógica eléctrica debe ser comprobable sin depender de la ventana principal. Evitar accesos directos desde el motor a widgets; migrar dependencias progresivamente mediante interfaces documentadas. Una fuente de verdad para el circuito, no copias incoherentes entre UI y motor.

## 4. Requisitos funcionales

### Editor de esquemáticos (P0)
- Colocar componentes, mover, rotar, conectar, eliminar, copiar y pegar.
- Cuadrícula, zoom, desplazamiento, selección múltiple y deshacer/rehacer.
- Propiedades editables, unidades explícitas, nombres de redes, nodos de unión distinguibles de cruces sin conexión.
- Búsqueda de componentes y favoritos; guardar/abrir proyectos locales.
- Mantener lectura de formatos upstream compatibles; no sobrescribir proyectos originales durante conversiones.
- Guardado atómico, recuperación de errores y formato versionado cuando se introduzcan cambios.

### Simulación e instrumentos (P0)
- Iniciar, pausar, reanudar, detener y reiniciar con comportamiento reproducible.
- Conservar componentes y circuitos de demostración existentes.
- Resistencias, condensadores, inductores, diodos, LED, fuentes, interruptores, transistores y lógica digital según soporte verificado.
- Osciloscopio, sondas, multímetro y generador de señales; preservar primero los instrumentos existentes.
- Mostrar voltajes, corrientes o estados con unidades correctas y avisos ante resultados inválidos.
- Reportar errores de convergencia, referencias flotantes y topologías inválidas cuando el motor pueda detectarlos.
- No representar modelos de prueba como equivalentes a modelos eléctricos validados.

### Experiencia de usuario (P0/P1)
- Diseño original, limpio, oscuro por defecto con opción clara; iconos propios o debidamente licenciados.
- Panel de componentes, lienzo central, inspector contextual e instrumentos acoplables.
- Atajos configurables, navegación por teclado y escalado HiDPI.
- Español e inglés mediante traducciones Qt; no incrustar nuevas cadenas sin mecanismo de traducción.
- Mantener UI receptiva durante simulaciones; no bloquearla con trabajo pesado.

### Microcontroladores (P1/P2)
- Preservar soporte existente AVR/Arduino y PIC con carga de firmware según formatos realmente admitidos.
- Validar GPIO, temporizadores, interrupciones, UART, SPI, I2C y ADC individualmente cuando el modelo los soporte.
- Añadir ESP32-S3 y STM32 como objetivos de investigación, no como capacidades garantizadas.
- Evaluar emuladores y periféricos concretos antes de prometer soporte; QEMU por sí solo no realiza co-simulación eléctrica.
- Mostrar matriz de SoC/placa/periférico/firmware y limitaciones conocidas.

### Simulación SPICE avanzada (P2)
- Integrar ngspice solamente tras un prototipo verificable, sin sustituir ciegamente el motor interactivo existente.
- Primer objetivo: análisis DC, AC y transitorio por separado con netlists verificadas.
- Segundo objetivo: estudiar sincronización híbrida con eventos digitales y MCU.
- Definir contrato de backend: inicialización, paso temporal, entradas, observaciones, reinicio, errores y capacidades.
- Validar adaptadores, modelos, convergencia y rendimiento antes de activar por defecto.

### Interoperabilidad PCB (P3)
- Comenzar por mapeo de símbolos/huellas y exportación de redes compatible con versiones concretas de KiCad.
- No prometer conversión perfecta sin pruebas de ida y vuelta.
- Priorizar el uso de KiCad para diseño y fabricación; un editor PCB interno será una decisión posterior, no parte del MVP.

### Automatización e IA (P3)
- API estructurada y versionada para consultar componentes, crear proyectos, conectar redes, editar parámetros, simular y obtener mediciones.
- Cliente Python y servidor MCP local, con herramientas pequeñas y datos validados.
- Las modificaciones deben ser reversibles y usar las mismas operaciones de dominio que la UI.
- Ejecutar simulaciones con límites de tiempo, memoria y tamaño del proyecto; no ejecutar scripts o comandos arbitrarios procedentes de proyectos sin autorización.
- No enviar proyectos, firmware ni señales a servicios externos por defecto.

## 5. Requisitos del motor

El objetivo inicial es proteger la estabilidad y reproducibilidad del núcleo existente, no reemplazarlo.

- Separar tiempo de simulación del reloj de pared y del refresco gráfico.
- Documentar el solver, sus supuestos, resolución, tolerancias, tratamiento de nodos y modelos no lineales actuales antes de cambiarlos.
- Instrumentar tiempos de paso, número de eventos y errores; no usar FPS como medida de exactitud eléctrica.
- Diseñar coordinación por eventos y pasos temporales compatibles con los backends, con manejo explícito de discontinuidades.
- Evitar pérdida silenciosa de eventos, carreras y dependencias del orden de ejecución de la UI.
- Si se combina SPICE con un emulador MCU, definir niveles lógicos, impedancias, conversiones ADC/DAC, timestamps, límites de paso y tratamiento de realimentación. No afirmar estabilidad sin pruebas.
- Separar muestras de medición y renderizado; limitar buffers, aplicar reducción de puntos para visualización sin falsear los datos originales.
- No inventar valores ante fallos del solver ni presentar resultados aproximados como mediciones reales.
- El software no certifica diseños físicos ni sustituye instrumental de laboratorio.

## 6. Fases y criterios de salida

### F0 — Auditoría y línea base (primera tarea obligatoria)
1. Inspeccionar repositorio y AGENTS.md existentes, rama, estado git, submódulos, licencias y dependencias.
2. Si no existe checkout, obtener el upstream indicado y fijar commit; no clonar encima de trabajo existente.
3. Compilar sin cambios invasivos en Debian 13. Registrar comandos, versiones y dependencias exactas.
4. Ejecutar ejemplos analógicos, digitales y MCU disponibles; documentar fallos preexistentes.
5. Mapear directorios reales, puntos de entrada, solver, bucle de eventos, emuladores, formatos y acoplamiento Qt.
6. Crear docs/ARCHITECTURE.md, docs/BASELINE.md y docs/ROADMAP.md o actualizar equivalentes existentes.
7. Registrar resultados comprobados, hipótesis e incertidumbres por separado.

Salida: build reproducible y pruebas de referencia documentadas. Si no compila, corregir exclusivamente los bloqueos de build razonables y describirlos antes de refactorizar.

### F1 — MVP nativo
- Preservar funcionalidad de upstream con una UI propia mejorada, apertura/guardado y controles de simulación.
- Crear harness de pruebas del núcleo y prototipo de separación UI/core.
- Migración Qt 6/CMake en cambios pequeños únicamente tras asegurar paridad funcional.

Salida: instalación local documentada, editor e instrumentos funcionales, ejemplos de referencia sin regresiones y sin nuevos fallos críticos.

### F2 — Mejoras de calidad
- Instrumentación, rendimiento, componentes, validación de simulaciones, ergonomía y persistencia.
- Probar ngspice como backend separado; estudiar MCU adicionales.

Salida: resultados eléctricos contrastados, límites explícitos y pruebas automatizadas del adaptador.

### F3 — Expansión
- Añadir periféricos y MCU validados, interoperabilidad KiCad, API Python/MCP, paquetes y CI ampliada.
- Cada familia/protocolo nuevo requiere ejemplo, documentación y pruebas.

No comenzar varias migraciones estructurales simultáneamente. Las fases son hitos, no fechas ni promesas de compatibilidad.

## 7. Pruebas y calidad

Crear o conservar pruebas reproducibles con referencias y tolerancias razonadas. Circuitos mínimos:

| Prueba | Referencia |
|---|---|
| Divisor 5 V, dos resistencias de 1 kΩ | 2,5 V en el punto medio con carga ideal |
| RC de 1 kΩ y 1 µF con escalón de 5 V | Constante de tiempo 1 ms; ~3,16 V al cabo de 1 ms |
| Red resistiva | Leyes de Kirchhoff y balance de corrientes dentro de tolerancia |
| Puertas lógicas | Tabla de verdad completa y eventos definidos |
| Reloj digital | Frecuencia y ciclo de trabajo configurados |
| MCU blink | Transiciones GPIO correspondientes al firmware de referencia |
| UART | Bytes y tiempos esperados con modelo compatible |
| Persistencia | Guardar, reabrir y conservar redes, propiedades y componentes |
| Simulación inválida | Error visible, sin bloqueo ni datos inventados |

- Comparar resultados con soluciones analíticas y, cuando proceda, ngspice.
- Registrar tolerancias por modelo; no relajar tolerancias solo para aprobar CI.
- Pruebas unitarias, integración y smoke tests de UI donde sean viables.
- Sanitizadores ASan/UBSan y revisión de memoria en configuraciones compatibles.
- Medir rendimiento sobre circuitos representativos; establecer objetivos cuantitativos después de la línea base.
- Validar compilación limpia en Debian 13; añadir otras plataformas después.
- No declarar una prueba aprobada si no se ejecutó realmente.

## 8. Normas para Claude, Codex y otros agentes

- Leer este archivo y las instrucciones locales antes de actuar. Inspeccionar el código y documentación, no asumir nombres de clases, APIs ni rutas.
- Trabajar sobre el repositorio real, con cambios pequeños, revisables y centrados en el objetivo autorizado.
- Comunicar en español; nombres de código, commits y comentarios técnicos preferentemente en inglés.
- Respetar estilo existente; no reformatear archivos completos sin motivo.
- No revertir cambios del usuario, borrar ramas, usar git reset --hard, force push ni instalar servicios globales sin autorización.
- Preferir dependencias mantenidas, portables y con licencia compatible. No añadir frameworks por comodidad.
- No ocultar errores mediante excepciones vacías, mocks permanentes, stubs que aparenten funcionar o desactivación de tests.
- Para modificaciones de arquitectura, documentar decisión, alternativas, riesgos y estrategia de reversión.
- Si varios agentes trabajan a la vez, acordar archivos/módulos y evitar ediciones superpuestas. Revisar git status y diffs antes de cada entrega.
- No compartir credenciales ni secretos; no incorporar archivos de configuración personal al repositorio.
- Al cerrar una tarea: resumir cambios, archivos, comandos exactos de compilación/test realmente ejecutados, resultados, limitaciones y siguiente paso.
- Mantener README, roadmap y documentación de desarrollo actualizados con hechos comprobados.
- No publicar repositorios, releases ni enviar datos externamente sin autorización del propietario.

## 9. Inicio de una nueva sesión

La primera instrucción efectiva para cualquier agente es ejecutar F0. Examinar el estado real y producir una línea base antes de reescribir la interfaz, actualizar Qt o integrar otro solver. Si existe una línea base válida, continuar desde el primer hito pendiente documentado y no repetir trabajo innecesariamente.

Objetivo de largo plazo: un laboratorio de electrónica libre, fiable, extensible y cómodo de usar en Linux, con diseño propio. La precisión, la estabilidad y la mantenibilidad tienen prioridad sobre la cantidad de funciones.
