#!/bin/bash
# Checks the library importers (-importsym) against reviewed reference output.
#   tests/interop/kicad/test_symbols.kicad_sym  KiCad library written for these tests
#   tests/interop/eagle/*.lbr                   Eagle libraries written for these tests
#   tests/interop/easyeda/*.json                EasyEDA Standard symbols written for these tests
#   tests/interop/*/expected*/                  reviewed .package files and reports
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

# 4. Eagle: device sets with pads, and a library with symbols only
EAGLE="$ROOT/tests/interop/eagle"
"$BIN" -importsym "$EAGLE/test_library.lbr" "$TMP/eagle" > "$TMP/eagle.txt"
check $? "eagle: exit code 0"
sed "s#$TMP/eagle#OUT#" "$TMP/eagle.txt" | diff -u "$EAGLE/expected/report.txt" -
check $? "eagle: report"
diff -r -u --exclude=report.txt "$EAGLE/expected" "$TMP/eagle"
check $? "eagle: package files"
"$BIN" -importsym "$EAGLE/symbols_only.lbr" "$TMP/eagle_sym" > /dev/null && diff -r -u "$EAGLE/expected_symbols_only" "$TMP/eagle_sym"
check $? "eagle: symbols only"

# 5. Bad Eagle input and unknown formats fail with exit code 1 and write nothing
printf '<?xml version="1.0"?>\n<eagle><drawing><library><symbols>' > "$TMP/broken.lbr"
"$BIN" -importsym "$TMP/broken.lbr" "$TMP/broken_lbr" 2> "$TMP/err.txt"
[ $? = 1 ] && grep -q "line" "$TMP/err.txt" && [ ! -e "$TMP/broken_lbr" ]
check $? "eagle: malformed XML rejected"
printf '<?xml version="1.0"?>\n<eagle><drawing><schematic/></drawing></eagle>' > "$TMP/sheet.lbr"
"$BIN" -importsym "$TMP/sheet.lbr" "$TMP/sheet" 2>/dev/null
[ $? = 1 ] && [ ! -e "$TMP/sheet" ]
check $? "eagle: schematic file rejected"
# 6. EasyEDA Standard: object and string heads; non-symbol JSON rejected
EASYEDA="$ROOT/tests/interop/easyeda"
"$BIN" -importsym "$EASYEDA/test_symbol.json" "$TMP/easyeda" > "$TMP/easyeda.txt"
check $? "easyeda: exit code 0"
sed "s#$TMP/easyeda#OUT#" "$TMP/easyeda.txt" | diff -u "$EASYEDA/expected/report.txt" -
check $? "easyeda: report"
"$BIN" -importsym "$EASYEDA/string_head.json" "$TMP/easyeda" > /dev/null
diff -r -u --exclude=report.txt "$EASYEDA/expected" "$TMP/easyeda"
check $? "easyeda: package files"
printf '{"head":{},"shape":["TRACK~1~2"]}' > "$TMP/pcb.json"
"$BIN" -importsym "$TMP/pcb.json" "$TMP/pcb" 2>/dev/null
[ $? = 1 ] && [ ! -e "$TMP/pcb" ]
check $? "easyeda: non-symbol document rejected"
printf '{"head":' > "$TMP/cut.json"
"$BIN" -importsym "$TMP/cut.json" "$TMP/cut" 2> "$TMP/err.txt"
[ $? = 1 ] && grep -q "offset" "$TMP/err.txt" && [ ! -e "$TMP/cut" ]
check $? "easyeda: malformed JSON rejected"

"$BIN" -importsym "$KICAD/expected/report.txt" "$TMP/txt" 2>/dev/null
[ $? = 1 ] && [ ! -e "$TMP/txt" ]
check $? "unknown format rejected"

exit $FAIL
