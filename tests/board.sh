#!/bin/sh
# The goal board (PLAN.md, "From here to the first flash"): every goal is a check the machine runs.
# The full board (before the first flash, the Council 4 Dec): the kitchen's gate FAILS when a file isn't in MAP.md, a
# download isn't fingerprinted, a number is neither a setting nor marked fixed (tests/numbers.py), a decision in
# DECISIONS.md isn't linked to its test (tests/decisions.py), shellcheck or pyflakes find a mistake, a file breaks the
# one layout (tabs, spaces at line ends), an Info page or part is missing or stale (tests/info-check.sh), or a guide
# is missing or broken (tests/docs-check.sh). check.yml cooks only after it passes.
# Only WARNINGS (said why in the Developer guide): automatic formatters (shfmt, clang-format) and cppcheck's style
# notes, and repeated code. The code's dense one-line style is on purpose: a formatter would split lines and part a
# number from the "fixed: why" on its line. --strict: the warnings fail too.
# (The layout at both screen sizes is checked by tests/layout.py on the test's screens, in check.yml.)
# Usage: sh tests/board.sh [--strict]     Needs: git, shellcheck; optional: shfmt, cppcheck, pyflakes, npx.
cd "$(dirname "$0")/.." || exit 1
# Where it runs (the audit, 5 Dec): it needs git and python3, which GOLEM2.0 itself doesn't carry (Python isn't in the
# base, on purpose). Run it on GitHub (Check's "board" part does), or in the practice room, or any Linux with them.
for t in git python3; do command -v $t >/dev/null 2>&1 || { echo "The goal board needs $t, which isn't here. Run it on GitHub (Actions > Check GOLEM2.0), or in the practice room (Developer guide, 'Where the goal board runs')."; exit 1; }; done
W=$(mktemp); G=$(mktemp); trap 'rm -f "$W" "$G"' EXIT
warn() { echo "  WARNING: $*"; echo x >> "$W"; }
gate() { echo "  GATE: $*"; echo x >> "$G"; }
have() { command -v "$1" >/dev/null 2>&1; }

echo "== The kitchen's gate: every file in MAP.md, every download fingerprinted (tests/map-check.sh)"
sh tests/map-check.sh | while IFS= read -r line; do
    case "$line" in MAP:\ every*) echo "  $line" ;; MAP:*) gate "${line#MAP: } (fix: git add the file, run sh tests/map-check.sh --refresh, then say what it is in MAP.md's table)" ;; *) echo "  $line" ;; esac
done

echo "== Code checkers"
SH=$(git ls-files recipe tests | while read -r f; do head -c 64 "$f" 2>/dev/null | grep -q '^#!.*sh' && echo "$f"; done)
C=$(git ls-files 'recipe/*.c' 'recipe/*.h' | grep -v '/vendor/')   # vendor/: others' code, kept as it came
PY=$(git ls-files '*.py')
have shellcheck || gate "shellcheck is missing here, so the shell scripts weren't checked (GitHub's check has it). fix: install shellcheck, or run the board on GitHub"
for t in shfmt clang-format cppcheck pyflakes npx; do have $t || warn "checker missing here, not checked: $t"; done
if have shellcheck; then
    n=$(shellcheck -S warning -f gcc $SH 2>/dev/null | tee /tmp/board-sc.txt | wc -l)
    [ "$n" = 0 ] || { gate "shellcheck (mistakes in shell scripts; the rules switched off are explained in .shellcheckrc): $n (fix: shellcheck -S warning FILE shows each line)"; head -n 10 /tmp/board-sc.txt | sed 's/^/      /'; }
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
    [ "$n" = 0 ] || { gate "pyflakes (mistakes and unused things in Python): $n (fix: pyflakes FILE shows each line)"; head -n 10 /tmp/board-py.txt | sed 's/^/      /'; }
fi
if have npx; then
    npx --yes jscpd@4.0.5 --silent --min-lines 8 --reporters console --format "bash,c,python,powershell" recipe tests > /tmp/board-dup.txt 2>&1
    n=$(grep -cE "^Clone found|Clone found" /tmp/board-dup.txt)
    [ "$n" = 0 ] || { warn "repeated code (8+ same lines in two places): $n"; grep -E "Clone found" -A2 /tmp/board-dup.txt | head -n 12 | sed 's/^/      /'; }
fi

n=0; for f in $SH $C $PY; do grep -qP '\t|[ \t]+$' "$f" 2>/dev/null && { [ $n -lt 5 ] && echo "      $f"; n=$((n + 1)); }; done
[ "$n" = 0 ] && echo "  the one layout: no tabs, no spaces at line ends (shell, C, Python)" || gate "layout: $n files have tabs or spaces at line ends (fix: spaces instead of tabs, nothing after a line's last letter)"

echo "== Every toolbox tool our scripts use is on the toolbox list (else the cook stops)"
lack=""; for t in $(cd recipe && grep -ho '\$bb [a-z0-9_.-]*' files/start files/udhcpc.script tools/* panel/pages panel/start-pages panel/golem-watch | cut -d' ' -f2 | sort -u); do
    grep -qE "^$t( |$)" recipe/toolbox.txt || lack="$lack $t"; done
[ -z "$lack" ] && echo "  every \$bb tool is in recipe/toolbox.txt" || gate "our scripts use toolbox tools not on recipe/toolbox.txt:$lack (fix: add it to recipe/toolbox.txt, or call the system's own, like /usr/bin/head)"

echo "== No hidden numbers: every number a setting, or marked fixed with why (tests/numbers.py)"
python3 tests/numbers.py | while IFS= read -r line; do
    case "$line" in *"no hidden numbers"*|"NUMBERS: 0 lines"*) echo "  $line" ;; *) gate "${line#NUMBERS: } (fix: python3 tests/numbers.py --list shows them; make each a setting, or end the line with: # fixed: why)" ;; esac
done

echo "== Every decision in DECISIONS.md linked to the test that proves it (tests/decisions.txt)"
python3 tests/decisions.py | while IFS= read -r line; do
    case "$line" in WARNING:*) gate "${line#WARNING: } (fix: python3 tests/decisions.py --new gives the line for tests/decisions.txt; end it with test: WORDS, rule or later)" ;; *) echo "  $line" ;; esac
done
[ "$(python3 tests/decisions.py | grep -c '^WARNING')" = 0 ] && echo "  OK: every decision is linked to the test that proves it"

for chk in info-check docs-check; do
    [ -f "tests/$chk.sh" ] || continue
    echo "== tests/$chk.sh"
    sh "tests/$chk.sh" | while IFS= read -r line; do case "$line" in FAIL:*) gate "${line#FAIL: }" ;; *) echo "  $line" ;; esac; done
done

n=$(wc -l < "$W"); g=$(wc -l < "$G")
echo "== Goal board: $g gate failures, $n warnings"
[ "$g" != 0 ] && { echo "FAIL: the kitchen's gate is closed (see the GATE lines above)"; exit 1; }
[ "$1" = --strict ] && [ "$n" != 0 ] && { echo "FAIL: the full board isn't clean yet"; exit 1; }
exit 0
