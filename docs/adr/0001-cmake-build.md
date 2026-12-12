# ADR 0001 — Build de la aplicación con CMake, en paralelo a qmake

- Estado: aceptado (paso 1 de la migración)
- Fecha: 2026-12-12

## Contexto
AGENTS.md §3 fija qmake al inicio y una migración gradual a CMake + Ninja, y §6 (F1)
la condiciona a la paridad funcional. Antes de este paso existían el harness de pruebas
(`tests/run_circuit_tests.sh`), la persistencia probada y valores de referencia exactos,
que permiten comparar dos builds.

## Decisión
1. Añadir `CMakeLists.txt` en la raíz que construye **solo la aplicación principal**.
   `SimulIDE.pri`/`build_XX` siguen siendo el build de referencia; los plugins siguen con
   qmake.
2. Paridad estricta con qmake: mismos fuentes (glob de `src`), mismos include dirs, C++11
   con extensiones GNU, nivel efectivo `-O2` sin fast-math, mismos warnings, `QT_NO_DEBUG`
   sin `NDEBUG`, `-fPIC` de Qt (sin `-fPIE`), `-export-dynamic`, zlib, las mismas marcas
   de fecha y el ejecutable en `executables/SimulIDE_2.1.0-RC1/`.
3. Traducciones: `lrelease` directo (Debian no trae el paquete CMake
   `Qt5LinguistTools`) escribiendo en `resources/qm`, como qmake; `qt5_add_resources` en
   vez de AUTORCC para que `rcc` dependa de los `.qm`.

## Alternativas
- Migrar todo (app y plugins) de una vez: descartado; dos migraciones a la vez (AGENTS §6).
- Pasar a Qt 6 a la vez: descartado; Qt 6 es el paso siguiente, por separado.
- Corregir `-Ofast` o los flags al migrar: descartado; cualquier cambio de flags va en un
  cambio propio, con la suite como árbitro.

## Verificación (2026-12-12)
- `cmake -S . -B build_cmake -G Ninja && cmake --build build_cmake`: OK en 70 s, los mismos
  17 avisos que qmake (preexistentes).
- Flags de compilación de `circmatrix.cpp` comparados con los de qmake: solo difieren en
  comillas, `-pipe`, el `-Ofast` anulado y la macro `simulide_EXPORTS` (sin uso).
- `tests/run_circuit_tests.sh build_cmake/executables/SimulIDE_2.1.0-RC1/simulide`: todo OK.
- Las 91 líneas de resultados de todas las suites (valores medidos con 9 cifras,
  descartes, diagnósticos) son idénticas con el binario de qmake y el de CMake.
- 12 915 símbolos exportados en ambos binarios; el plugin AVR (qmake) resuelve todos sus
  símbolos contra el binario de CMake. Arranque de la GUI (offscreen) sin errores.

## Riesgos y reversión
- Windows: falta portar el icono y la biblioteca de importación `libsimulide.a` para los
  plugins (anotado como `shortcut:` en `CMakeLists.txt`). macOS no está portado.
- Reversión: borrar `CMakeLists.txt`; qmake no se ha tocado.

## Siguientes pasos
1. Plugins con CMake (`plugins/*`), misma verificación.
2. Retirar qmake cuando app y plugins tengan paridad y la documentación de build apunte a
   CMake.
3. Qt 6, en cambios pequeños, con la suite como red.
