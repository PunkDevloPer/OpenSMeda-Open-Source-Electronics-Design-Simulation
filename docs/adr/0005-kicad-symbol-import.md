# ADR 0005 — Importar símbolos de KiCad como paquetes sin simulación

- Estado: aceptado (2026-12-16)
- Fecha: 2026-12-16

## Contexto
El propietario pide un módulo para importar bibliotecas de otros EDA, empezando por los
formatos más fáciles de leer (KiCad, EasyEDA, Eagle). AGENTS.md sitúa la
interoperabilidad en P3 (fase F3), así que esto es un adelanto de fase, decidido por el
propietario.

Un símbolo de biblioteca solo trae dibujo, pines y propiedades. No tiene comportamiento
eléctrico. AGENTS.md §4 pide no presentar algo que no simula como si fuera un modelo.

## Decisión
1. **Destino:** un `.package` de SimulIDE por símbolo (y por unidad si el símbolo tiene
   varias), con los pines y una caja como cuerpo. Es el formato que ya usan los
   subcircuitos y los MCU, y al soltarlo en el lienzo crea un componente «Package». No
   se genera ningún subcircuito ni entrada en la paleta: el paquete no simula, y el
   archivo lo dice en un comentario.
2. **Primer formato:** KiCad `.kicad_sym` (KiCad 6 en adelante, expresiones S). Es un
   formato abierto con especificación pública
   (https://dev-docs.kicad.org/en/file-formats/sexpr-intro/), es el EDA que AGENTS.md
   prioriza y se puede comprobar con archivos reales. EasyEDA (JSON sin especificación
   oficial) y Eagle (`.lbr`, XML) vendrán después sobre el mismo modelo intermedio.
3. **Código:** `src/interop/`, sin dependencias de la ventana (solo QtCore), para poder
   probarlo sin GUI. Lo usan una opción de línea de órdenes y un diálogo.
4. **Conversión** (comprobada con archivos de KiCad 9 y el op-amp de
   `Simulation_SPICE`):
   - KiCad usa milímetros con la Y hacia arriba; el `at` del pin es el punto de conexión
     y su ángulo apunta hacia el cuerpo. SimulIDE usa una rejilla de 8 px por 2,54 mm,
     Y hacia abajo, y el ángulo del pin indica el lado de la caja (0 derecha, 90 arriba,
     180 izquierda, 270 abajo). Ángulo SimulIDE = (ángulo KiCad + 180) mod 360.
   - Cuerpo: la caja que contiene los extremos interiores de los pines y los rectángulos
     del dibujo, redondeada a la rejilla. Los demás dibujos (triángulos, arcos) no se
     convierten.
   - Pines: `id` = número del pin, etiqueta = nombre; `~{X}` (barra superior completa)
     pasa a `!X`; `no_connect` pasa a `nc` e `inverted` a `inv`.
   - Unidades: la 0 es común a todas; con más de una unidad se escribe un paquete por
     unidad. Solo el estilo de cuerpo 1 (el estilo 2, De Morgan, se ignora).
   - `extends`: el símbolo derivado usa los pines y el dibujo del padre.
5. **Archivos:** no se sobrescribe ningún archivo existente; se avisa y se salta.
   Escritura atómica (`QSaveFile`).
6. **Licencias:** el importador lee archivos que aporta el usuario y no se incluye
   ninguna biblioteca de terceros en el repositorio. Las pruebas usan un archivo escrito
   para este proyecto.

## Alternativas
- Convertir también el dibujo a una imagen de fondo del paquete: aplazado; la caja basta
  para colocar y conectar, y el dibujo exige rasterizar arcos y textos.
- Generar un subcircuito con el paquete: descartado por ahora; aparecería en la paleta
  como si simulara.
- Empezar por EasyEDA: descartado; su formato no tiene especificación oficial.

## Riesgos
- La especificación no documenta la sintaxis de pin oculto ni el escape de cadenas: se
  aceptan `hide` y `(hide yes)`, y `\"` y `\\` dentro de cadenas.
- Pines de símbolos que no están en la rejilla de 1,27 mm quedan a posiciones no enteras.

## Reversión
Borrar `src/interop/`, la opción de línea de órdenes y la entrada de menú. No cambia
ningún formato de SimulIDE.
