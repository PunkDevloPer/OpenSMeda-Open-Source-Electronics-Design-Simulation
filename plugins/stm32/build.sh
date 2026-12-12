#!/bin/bash
# Builds the stm32 plugin out-of-source in plugins/stm32/build.
#   Objects:  build/obj
#   Plugin:   build/bin/libstm32.so
#
# Environment:
#   JOBS              parallel make jobs (default: nproc)
#   PLUGIN_HOST_DIR   SimulIDE executable folder (Windows only, passed to qmake)

set -e

PLUGIN_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$PLUGIN_DIR/build"
JOBS="${JOBS:-$(nproc 2>/dev/null || echo 6)}"

# QEMU-based plugin: needs files produced by upstream's QEMU staging step (QEMU binary,
# ROM images, generated sources), which are not in the repository. Without them, skip
# (exit 77) instead of failing halfway.
missing=()
for f in src/stm32assets.h resources/qemu_linux.qrc; do [ -e "$PLUGIN_DIR/$f" ] || missing+=("$f"); done
for qrc in "$PLUGIN_DIR"/resources/*.qrc; do
    while read -r f; do [ -e "$PLUGIN_DIR/resources/$f" ] || missing+=("resources/$f"); done \
        < <(grep -o '<file>[^<]*</file>' "$qrc" | sed 's/<[^>]*>//g')
done
if [ "${#missing[@]}" -gt 0 ]; then
    echo "SKIP: stm32 needs staged QEMU files that are not in the repository:"
    printf '  %s\n' "${missing[@]}"
    exit 77
fi

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"
qmake "$PLUGIN_DIR/stm32.pro"
make -j"$JOBS"
