#!/bin/sh
# The goal board (PLAN.md, "From here to the first flash"): every goal is a check the machine runs.
# The basic board (the first flash, 4 Dec): the kitchen's gate FAILS when a file isn't in MAP.md or a download
# isn't fingerprinted (and check.yml cooks only after it passes; publishing also needs every test part passed).
# The other goals only WARN for now: code checkers (format, unused, repeated code) and every decision in
# DECISIONS.md linked to the test that proves it. --strict: those fail too (the full board, after the flash).
# (The layout at both screen sizes is checked by tests/layout.py on the test's screens, in check.yml.)
# Usage: sh tests/board.sh [--strict]     Needs: git, shellcheck; optional: shfmt, cppcheck, pyflakes, npx.
cd "$(dirname "$0")/.." || exit 1
W=$(mktemp); trap 'rm -f "$W"' EXIT
warn() { echo "  WARNING: $*"; echo x >> "$W"; }
have() { command -v "$1" >/dev/null 2>&1; }

echo "== The kitchen's gate: every file in MAP.md, every download fingerprinted (tests/map-check.sh)"
G=$(mktemp); trap 'rm -f "$W" "$G"' EXIT
sh tests/map-check.sh | while IFS= read -r line; do
    case "$line" in MAP:\ every*) echo "  $line" ;; MAP:*) echo "  GATE: ${line#MAP: }"; echo x >> "$G" ;; *) echo "  $line" ;; esac
done

echo "== Code checkers"
SH=$(git ls-files recipe tests | while read -r f; do head -c 64 "$f" 2>/dev/null | grep -q '^#!.*sh' && echo "$f"; done)
C=$(git ls-files 'recipe/*.c' 'recipe/*.h')
PY=$(git ls-files '*.py')
for t in shellcheck shfmt clang-format cppcheck pyflakes npx; do have $t || warn "checker missing here, not checked: $t"; done
if have shellcheck; then
    n=$(shellcheck -S warning -f gcc $SH 2>/dev/null | tee /tmp/board-sc.txt | wc -l)
    [ "$n" = 0 ] || { warn "shellcheck (mistakes and unused things in shell scripts): $n"; head -n 10 /tmp/board-sc.txt | sed 's/^/      /'; }
fi
if have shfmt; then
    n=$(shfmt -l -i 4 -ci $SH 2>/dev/null | wc -l)
    [ "$n" = 0 ] || warn "format: $n shell scripts aren't in the one style (shfmt -i 4 -ci)"
fi
if have clang-format; then
    n=0; for f in $C; do clang-format --style='{BasedOnStyle: LLVM, IndentWidth: 4, ColumnLimit: 0}' "$f" | cmp -s - "$f" || n=$((n + 1)); done
    [ "$n" = 0 ] || warn "format: $n C files aren't in the one style (clang-format)"
fi
if have cppcheck; then
    n=$(cppcheck -q --enable=unusedFunction,style --template='{file}:{line}: {message}' $C 2>&1 | tee /tmp/board-cpp.txt | grep -c .)
    [ "$n" = 0 ] || { warn "cppcheck (unused and doubtful C): $n"; head -n 10 /tmp/board-cpp.txt | sed 's/^/      /'; }
fi
if have pyflakes; then
    n=$(pyflakes $PY 2>&1 | tee /tmp/board-py.txt | grep -c .)
    [ "$n" = 0 ] || { warn "pyflakes (unused things in Python): $n"; head -n 10 /tmp/board-py.txt | sed 's/^/      /'; }
fi
if have npx; then
    npx --yes jscpd@4.0.5 --silent --min-lines 8 --reporters console --format "bash,c,python,powershell" recipe tests > /tmp/board-dup.txt 2>&1
    n=$(grep -cE "^Clone found|Clone found" /tmp/board-dup.txt)
    [ "$n" = 0 ] || { warn "repeated code (8+ same lines in two places): $n"; grep -E "Clone found" -A2 /tmp/board-dup.txt | head -n 12 | sed 's/^/      /'; }
fi

echo "== Every decision in DECISIONS.md linked to the test that proves it (tests/decisions.txt)"
python3 tests/decisions.py | while IFS= read -r line; do
    case "$line" in WARNING:*) warn "${line#WARNING: }" ;; *) echo "  $line" ;; esac
done

n=$(wc -l < "$W"); g=$(wc -l < "$G")
echo "== Goal board: $g gate failures, $n warnings"
[ "$g" != 0 ] && { echo "FAIL: the kitchen's gate is closed (a file not in MAP.md, or a download without a fingerprint)"; exit 1; }
[ "$1" = --strict ] && [ "$n" != 0 ] && { echo "FAIL: the full board isn't clean yet"; exit 1; }
exit 0
