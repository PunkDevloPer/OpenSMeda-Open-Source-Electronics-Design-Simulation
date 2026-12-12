# ADR 0002 — Plugins con CMake, en paralelo a qmake

- Estado: aceptado (paso 2 de la migración, sigue a ADR 0001)
- Fecha: 2026-12-12

## Contexto
ADR 0001 añadió el build CMake de la aplicación. Los plugins (`plugins/*`) seguían solo
con qmake (`commonplugin.pri`, `hostbuild.pri`, `build_plugins.sh`). Se compilan contra
las cabeceras del host y resuelven sus símbolos en el ejecutable, así que deben usar el
mismo compilador, Qt y flags.

## Decisión
1. `plugins/CMakeLists.txt`, incluido desde el `CMakeLists.txt` raíz (opción
   `SIMULIDE_BUILD_PLUGINS`, por defecto ON). Salida: `<build>/plugins/bin/lib<n>.so`.
2. Paridad con qmake: bibliotecas `MODULE`, `QT_PLUGIN`, `QT_NO_DEBUG`, Qt Core/Gui/Xml/
   Widgets. Los plugins de host (`avr`, `i51`, `mcs65`, `pic`, `z80`) reutilizan los
   include dirs y opciones del host desde el `CMakeLists.txt` raíz (`HOST_INCLUDE_DIRS`,
   `HOST_COMPILE_OPTIONS`), sin `src/angel/JIT`, como `hostbuild.pri`. `testplugin` usa
   solo `commonplugin.pri`.
3. `stm32` y `espressif` solo se añaden si existe `resources/qemu_linux.qrc` (marca de
   la preparación de QEMU de upstream, ausente); si no, se omiten con un mensaje.
4. qmake (`build_plugins.sh`) se mantiene en paralelo.

## Alternativas
- Un proyecto CMake independiente por plugin, como los `build.sh`: descartado; duplicaría
  flags e include dirs y permitiría que host y plugins divergieran.
- Portar Windows ahora: descartado; necesita la biblioteca de importación del host, que
  tampoco está portada (ADR 0001).

## Verificación (2026-12-12)
- Build desde cero `cmake -S . -B <dir> -G Ninja && cmake --build <dir>`: OK en 73 s
  (app + 6 plugins); stm32 y espressif omitidos con mensaje.
- Flags de `avradc.cpp` iguales a los de qmake (salvo comillas, `-pipe`, el `-Ofast`
  anulado y la macro `avr_EXPORTS`, sin uso). Avisos: los mismos 5 `-Wmaybe-uninitialized`
  de AVR que da qmake en un build limpio.
- Tablas de símbolos dinámicos (`nm -D`) idénticas entre los `.so` de qmake y de CMake en
  los 6 plugins.
- Los 6 `.so` de CMake copiados a `$XDG_DATA_HOME/simulide/data` se cargan en el binario
  de CMake con sus conjuntos de componentes (avr.xml, i51.xml, mcs65.xml, pics.xml,
  z80.xml) y `TestPlugin: initialize()`.
- No probado: ejecución de firmware; no hay circuitos de prueba MCU en la suite.

## Riesgos y reversión
- Windows no portado (aviso en CMake). Preparación parcial de QEMU: solo se mira
  `qemu_linux.qrc` (anotado como `shortcut:`).
- Reversión: borrar `plugins/CMakeLists.txt` y el `add_subdirectory` del raíz.

## Siguientes pasos
1. Retirar qmake cuando la documentación de build apunte a CMake.
2. Qt 6.
