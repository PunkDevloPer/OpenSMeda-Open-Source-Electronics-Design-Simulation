#!/bin/bash
# Runs the reference circuits through SimulIDE batch mode (-test).
#   tests/circuits/<suite>/  every circuit must pass      -> expect exit 0
#   tests/circuits/negative/ each circuit must fail alone -> expect exit 1
#   tests/circuits/known_defects/ like negative, but each one documents a real
#       engine defect (strict xfail): if it starts passing, move it to a suite.
# Negative controls prove the harness can still report failures.
# Every circuit is saved and reopened before it runs (BatchTest persistence check);
# persist_disk_full makes that save fail on a full disk and expects a reported failure.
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

# Save on a full disk: the temporary folder sits on a full 64 KiB tmpfs (user namespace)
if unshare -rmn true 2>/dev/null; then
    one="$XDG_TMP/persist_disk_full"; full="$XDG_TMP/full"; log="$XDG_TMP/persist_disk_full.log"
    mkdir -p "$one" "$full" && cp "$CIRCS/analog/divider_5V_2x1k.sim2" "$one/"
    XDG_DATA_HOME="$XDG_TMP" QT_QPA_PLATFORM=offscreen timeout 120 unshare -rmn sh -c \
        'mount -t tmpfs -o size=64k tmpfs "$1" && dd if=/dev/zero of="$1/fill" bs=1k count=63 2>/dev/null
         TMPDIR="$1" "$2" -nogui -test "$3"' sh "$full" "$BIN" "$one" > "$log" 2>&1
    rc=$?
    if [ "$rc" -eq 1 ] && grep -q '"save failed"' "$log"; then
        echo "OK    persist_disk_full (exit 1, save failure reported)"
    else
        echo "FAIL  persist_disk_full (exit $rc, expected 1 with \"save failed\")"; failed=1
    fi
else
    echo "SKIP  persist_disk_full (needs 'unshare -rm')"
fi

exit $failed
