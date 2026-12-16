# ADR 0005: geometría PCB rectangular y A* inicial

Fecha: 2026-12-16. Estado: implementación inicial, sin integración funcional con la interfaz ni exportación PCB.

## Decisión

Introducir en `pcb/` una biblioteca C++ independiente de Qt. `geometry` trabaja con coordenadas enteras en nanómetros limitadas a ±10¹² nm y comprueba intersecciones entre segmentos completos y rectángulos cerrados. Los obstáculos se expanden conservadoramente usando la mitad de anchura de pista redondeada hacia arriba más la separación; tocar el rectángulo expandido cuenta como colisión. El rectángulo envolvente puede rechazar rutas geométricamente válidas. El borde físico de la placa se comprueba por separado con ancho y margen; la placa admitida es rectangular.

`routeGrid` ejecuta A* determinista en una sola capa y ocho direcciones, con paso configurable y costes enteros 10 (ortogonal) y 14 (diagonal), heurística octil compatible y orden de visita fijo. Cada movimiento comprueba su segmento completo. La cuadrícula está anclada al mínimo del rectángulo, y sus dimensiones y extremos deben estar alineados. La búsqueda admite como máximo un millón de celdas y devuelve estados distintos para entrada inválida, límite de celdas y agotamiento del espacio. La ausencia de ruta solo se refiere a esta cuadrícula y geometría conservadora.

## Alternativas, riesgos y reversión

No se ha seleccionado aún Clipper2, Boost.Geometry ni CGAL: es necesario evaluarlos para contornos, pads y polígonos reales antes de incorporarlos. La implementación actual no resuelve formas curvas, agujeros, pads, pares de redes, vías, componentes, conexiones desde netlist, DRC integral ni multicapa. No equivale a validación de fabricación. Usa `__int128` para productos geométricos exactos con GCC/Clang: la compilación con MSVC no se ha verificado y requerirá una alternativa portable. No se han ejecutado benchmarks ni tests con PCB reales.

La integración de compilación agrega una biblioteca estática y prueba CTest. Retirar ambos y los archivos `geometry`/`grid_router` revierte esta fase sin cambiar esquemáticos o el motor de simulación. El núcleo de conectividad y la biblioteca geométrica siguen sin ser utilizados por la GUI.
