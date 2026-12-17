# ADR 0004: base de conectividad PCB sin interfaz

Fecha: 2026-12-16. Estado: inicial; no decide el motor geométrico ni el formato PCB.

## Contexto

OpenSMeda parte de SimulIDE; `Circuit` conserva componentes, nodos y conectores, `Connector` apunta a dos `Pin` y `Pin` hereda de objetos gráficos y de simulación. No se ha identificado un modelo PCB. El prototipo OpenSMRoute es Rust separado y no valida las reglas completas de KiCad; enlazarlo ahora duplicaría modelos y requiere una decisión específica de lenguaje y licencias.

## Decisión

Introducir en `pcb/` una biblioteca C++ sin Qt que agrupe terminales explícitos por conexiones mediante unión de conjuntos. Los identificadores son pares componente/pin, los terminales desconocidos o duplicados son errores y la salida se ordena de forma determinista. Se compila como biblioteca en CMake y tiene una prueba headless en CTest. Esta pieza no extrae aún la red del esquemático ni identifica pads, nodos o símbolos de alimentación: habrá que diseñar y probar un adaptador que preserve su semántica real.

## Alternativas y riesgos

Reutilizar `eNode` o `Pin` acoplaría el dominio PCB a simulación e interfaz; copiar código Rust ahora anticiparía la decisión de interoperabilidad y licencias. La nueva pieza no pretende reemplazar el grafo eléctrico existente ni certifica que un circuito físico esté conectado. CMake enlaza la biblioteca pero ninguna función de la aplicación la invoca todavía; qmake permanece sin cambios. Evaluar las bibliotecas geométricas por separado y conservar formatos `.sim1/.sim2` intactos.

## Reversión

Eliminar la biblioteca, la prueba y las líneas CMake correspondientes; no cambia esquemas ni estado guardado. Para incorporar la extracción de redes se requerirán pruebas de nodos de unión, buses, etiquetas y pines implícitos antes de exponerla al usuario.

## Primera extracción `.sim2` (2026-12-16)

Se añade un adaptador de lectura separado, `pcb_sim2_netlist`, que utiliza Qt Core para analizar XML y entrega terminales al núcleo sin Qt. La herramienta headless `pcb-netlist` emite JSON versionado y no modifica el esquema. La primera versión solo interpreta resistencias, condensadores e inductores con pines `lPin`/`rPin`, nodos de unión de tres pines, túneles con nombre que no sean buses y conectores explícitos. Rechaza cualquier otro tipo, referencias ausentes, identificadores duplicados, múltiples cables por pin y XML inválido. Esto no es un lector completo `.sim2`; en particular no interpreta buses, túneles sin nombre, alimentación, subcircuitos ni mapeo de huellas. Los nombres de túnel permiten unir redes, pero no se exportan como nombres de red en el JSON. Los identificadores de pin exportados son nombres internos de SimulIDE, no números de pata física. No se debe consumir este JSON como netlist de fabricación.

La extracción de pines `lPin` y `rPin` deriva de `src/components/comp2pin.cpp`; los tres pines de `Node` y su conectividad derivan de `src/components/node.cpp`; los extremos de cables se serializan en `src/gui/circuitwidget/connector.cpp`. La lectura estática no accede al `Circuit` vivo: se requieren pruebas adicionales antes de integrar la acción en GUI.

La unión por nombre de túnel sigue `Tunnel::registerEnode` y `setGroupName` en `src/components/connectors/tunnel.cpp`. Se rechazan nombres vacíos y codificaciones especiales aún no verificadas, y `IsBus` distinto de `false`; no se interpreta la semántica de buses.

Las clases `Capacitor` e `Inductor` derivan de `Reactive`, que a su vez deriva de `Comp2Pin`; por ello se extraen sus pines exteriores `lPin`/`rPin` sin unirlos entre sí. `Ground` no se convierte implícitamente: en SimulIDE es un `IoPin` de fuente a 0 V, lo que no demuestra una unión física entre símbolos de masa. Se necesita un criterio de mapeo explícito antes de exportarlos a PCB.
