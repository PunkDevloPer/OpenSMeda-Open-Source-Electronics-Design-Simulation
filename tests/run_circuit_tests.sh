#!/bin/bash
# Runs the reference circuits through SimulIDE batch mode (-test).
#   tests/circuits/<suite>/  every circuit must pass      -> expect exit 0
#   tests/circuits/negative/ each circuit must fail alone -> expect exit 1
#   tests/circuits/known_defects/ like negative, but each one documents a real
#       engine defect (strict xfail): if it starts passing, move it to a suite.
# Negative controls prove the harness can still report failures.
#
# Isolated: temporary XDG_DATA_HOME (user config untouched), offscreen Qt,
# and no network when 'unshare -rn' is available.
#
# Usage: tests/run_circuit_tests.sh [path/to/simulide]

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$ROOT/build_XX/executables/SimulIDE_2.1.0-RC1/simulide}"
CIRCS="$ROOT/tests/circuits"

if [ ! -x "$BIN" ]; then echo "simulide not found: $BIN"; exit 2; fi

XDG_TMP="$(mktemp -d)"
trap 'rm -rf "$XDG_TMP"' EXIT

NONET=()
unshare -rn true 2>/dev/null && NONET=(unshare -rn)

run() { # $1 folder, $2 expected exit code
    local log="$XDG_TMP/$(basename "$1").log"
    XDG_DATA_HOME="$XDG_TMP" QT_QPA_PLATFORM=offscreen \
        timeout 120 "${NONET[@]}" "$BIN" -nogui -test "$1" > "$log" 2>&1
    local rc=$?
    if [ "$rc" -eq "$2" ]; then
        echo "OK    $(basename "$1") (exit $rc)"
    else
        echo "FAIL  $(basename "$1") (exit $rc, expected $2)"
        grep -E "Test failed|Tests failed|FAILED" "$log" | sed 's/^/      /'
        failed=1
    fi
}

failed=0
for dir in "$CIRCS"/*/; do
    case "$(basename "$dir")" in negative|known_defects) continue;; esac
    run "${dir%/}" 0
done
for kind in negative known_defects; do
    for circ in "$CIRCS"/$kind/*.sim2; do  # One by one: each must fail on its own
        [ -e "$circ" ] || continue
        neg="$XDG_TMP/${kind}_$(basename "$circ" .sim2)"
        mkdir -p "$neg" && cp "$circ" "$neg/"
        run "$neg" 1
    done
done

exit $failed
