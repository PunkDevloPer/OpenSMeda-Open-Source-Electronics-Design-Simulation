#!/bin/bash
# Checks the library importers (-importsym) against reviewed reference output.
#   tests/interop/kicad/test_symbols.kicad_sym  library written for these tests
#   tests/interop/kicad/expected/               reviewed .package files and report
# Also checks that existing files are not overwritten and that bad input fails.
#
# Usage: tests/run_interop_tests.sh [path/to/simulide]

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$ROOT/build_XX/executables/SimulIDE_2.1.0-RC1/simulide}"
KICAD="$ROOT/tests/interop/kicad"

if [ ! -x "$BIN" ]; then echo "simulide not found: $BIN"; exit 2; fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
FAIL=0
check() { if [ "$1" = 0 ]; then echo "OK   $2"; else echo "FAIL $2"; FAIL=1; fi; }

# 1. Conversion: same files, same content, same report
"$BIN" -importsym "$KICAD/test_symbols.kicad_sym" "$TMP/out" > "$TMP/report.txt"
check $? "kicad: exit code 0"
sed "s#$TMP/out#OUT#" "$TMP/report.txt" | diff -u "$KICAD/expected/report.txt" -
check $? "kicad: report"
diff -r -u --exclude=report.txt "$KICAD/expected" "$TMP/out"
check $? "kicad: package files"

# 2. A second import keeps the files already there
cp "$TMP/out/BOX4.package" "$TMP/box4.before"
"$BIN" -importsym "$KICAD/test_symbols.kicad_sym" "$TMP/out" > "$TMP/report2.txt"
grep -q "BOX4.package: already exists, not overwritten" "$TMP/report2.txt" && ! grep -q "^written" "$TMP/report2.txt" \
    && cmp -s "$TMP/box4.before" "$TMP/out/BOX4.package"
check $? "kicad: existing files not overwritten"

# 3. Bad input fails with exit code 1 and writes nothing
printf '(kicad_symbol_lib (symbol "X" (pin input line (at 0 0 0)' > "$TMP/broken.kicad_sym"
"$BIN" -importsym "$TMP/broken.kicad_sym" "$TMP/broken" 2> "$TMP/err.txt"
[ $? = 1 ] && grep -q "unexpected end of file" "$TMP/err.txt" && [ ! -e "$TMP/broken" ]
check $? "kicad: truncated file rejected"
printf '(not_a_library)' > "$TMP/other.kicad_sym"
"$BIN" -importsym "$TMP/other.kicad_sym" "$TMP/other" 2>/dev/null
[ $? = 1 ] && [ ! -e "$TMP/other" ]
check $? "kicad: other S-expression file rejected"

exit $FAIL
