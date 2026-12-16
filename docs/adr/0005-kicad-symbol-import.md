# ADR 0005 — Importar símbolos de KiCad, Eagle y EasyEDA como paquetes sin simulación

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
   prioriza y se puede comprobar con archivos reales. EasyEDA (JSON) y Eagle (`.lbr`, XML) vendrán después sobre el mismo modelo intermedio.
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

## Ampliación: Eagle (2026-12-16)
- `.lbr` (XML de Eagle 6+) con `QXmlStreamReader` (no descarga `eagle.dtd` y limita la
  expansión de entidades). La DTD no se publica en la red; las reglas se tomaron de la
  documentación de importación de KiCad (https://dev-docs.kicad.org/en/import-formats/eagle/)
  y de su importador (`sch_io_eagle.cpp`, `loadPin`): milímetros con Y hacia arriba; el
  `(x,y)` del pin es el punto de conexión y `rot` R0 apunta hacia +X, igual que el ángulo 0
  de KiCad; longitudes `point`/`short`/`middle`/`long` = 0/2,54/5,08/7,62 mm (`long` por
  defecto). El reflejo `M` se aplica (KiCad lo ignora en los pines).
- Un paquete por *device set*, o uno por puerta si tiene varias. Los números de pin salen
  de los `<connect pad>` del primer dispositivo; con varios pads se usa el primero y se
  avisa. Sin dispositivos ni conexiones, el id es el nombre del pin. Una biblioteca sin
  *device sets* se importa por símbolos.
- Cuerpo: cables y rectángulos de la capa 94 («Symbols»). Nombres: se quita el sufijo
  `@n`; `!X` (barra completa) pasa a `!X` y las barras parciales se quitan.
- Código común de KiCad y Eagle en `packagewriter.{h,cpp}` (modelo y escritura) y
  `libraryimport.{h,cpp}` (elige el formato por la extensión).

## Ampliación: EasyEDA Standard (2026-12-16)
- Un símbolo por archivo `.json` (documento de biblioteca esquemática de EasyEDA Standard;
  EasyEDA Pro no está cubierto). Formato abierto documentado por EasyEDA en
  https://github.com/easyeda/easyeda-documents (`Open-File-Format/schematic.md`, repositorio
  archivado): píxeles con Y hacia abajo y figuras como cadenas separadas por `~`.
- Escala: 10 px por paso de 100 mil (0,254 mm/px), la rejilla de EasyEDA; la documentación
  no da el factor de forma explícita.
- Pin: el punto (`^^x~y`) es el de conexión; la dirección y la longitud salen de su trazo
  (`M x y h -20`, `v`, `L`), no del campo de rotación. Número: el del pin; si está vacío, el
  número SPICE. Nombre visible como etiqueta; punto inversor como `inv`; `display` vacío
  como pin oculto.
- Cuerpo: `R`, `PL` y `PG`. Cabecera como objeto (`head.x`, `head.y`, `c_para.name`) o como
  cadena (`tipo~versión~x~y~clave`valor`…`), también dentro de `dataStr`.
- Se rechaza un JSON sin pines de símbolo (por ejemplo, un PCB). No se lee `docType`,
  porque la documentación no deja claro su número para bibliotecas.

## Alternativas
- Convertir también el dibujo a una imagen de fondo del paquete: aplazado; la caja basta
  para colocar y conectar, y el dibujo exige rasterizar arcos y textos.
- Generar un subcircuito con el paquete: descartado por ahora; aparecería en la paleta
  como si simulara.
- Empezar por EasyEDA: descartado; su documentación es menos completa que la de KiCad.

## Riesgos
- La especificación no documenta la sintaxis de pin oculto ni el escape de cadenas: se
  aceptan `hide` y `(hide yes)`, y `\"` y `\\` dentro de cadenas.
- Pines de símbolos que no están en la rejilla de 1,27 mm quedan a posiciones no enteras.

## Reversión
Borrar `src/interop/`, la opción de línea de órdenes y la entrada de menú. No cambia
ningún formato de SimulIDE.
