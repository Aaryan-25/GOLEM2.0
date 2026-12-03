#!/bin/sh
# The goal board (PLAN.md, "From here to the first flash"): every goal is a check the machine runs.
# For now it only WARNS (it always ends "passed"); with --strict it fails on any warning: the kitchen's gate.
# Goals checked here: every file in MAP.md · every download fingerprinted · code checkers (format, unused,
# repeated code) · every decision in DECISIONS.md linked to the test that proves it.
# (The layout at both screen sizes is checked by tests/layout.py on the test's screens, in check.yml.)
# Usage: sh tests/board.sh [--strict]     Needs: git, shellcheck; optional: shfmt, cppcheck, pyflakes, npx.
cd "$(dirname "$0")/.." || exit 1
W=$(mktemp); trap 'rm -f "$W"' EXIT
warn() { echo "  WARNING: $*"; echo x >> "$W"; }
have() { command -v "$1" >/dev/null 2>&1; }

echo "== Every file in MAP.md"
git ls-files | while read -r f; do
    b=${f##*/}
    # (named in MAP.md by its path or its name, as a table cell, **bold** or `code`)
    grep -qE "(\| |\*\*|\`|/)($(printf '%s' "$f" | sed 's/[.[\*^$]/\\&/g')|$(printf '%s' "$b" | sed 's/[.[\*^$]/\\&/g'))( \||\*\*|\`|[ ,:)])" MAP.md \
        || warn "not in MAP.md: $f"
done

echo "== Every download fingerprinted"
# A download: something fetched and kept (curl/wget into a file, git clone, a kitchen image, pip/npx).
# (A curl that only checks a connection, into /dev/null or headers only, isn't a download.)
# Fingerprinted: a sha256 or fingerprint check, or a pinned 40/64-letter fingerprint, within a few lines of it.
git ls-files recipe tests .github | while read -r f; do
    grep -nE "(curl|wget)[^#]*https?://|git clone[^#]*https?://|ghcr\.io|docker\.io|pip install|npx " "$f" 2>/dev/null \
    | grep -vE "api\.github\.com|https?://(10\.0\.2\.2|127\.0\.0\.1|\\\$addr)|^[0-9]+:\s*#" \
    | grep -vE "curl [^|;&]*(-o /dev/null|-s?I )" | while IFS=: read -r n line; do
        case "$line" in *curl*|*wget*) echo "$line" | grep -qE " (-[a-zA-Z]*[oO]|--output|-P) " || continue ;; esac
        from=$((n > 4 ? n - 4 : 1))
        sed -n "${from},$((n + 8))p" "$f" | grep -qiE "sha256|sha512|fingerprint|rev-parse|verify|[0-9a-f]{40}|@sha256:" \
            || warn "download without a fingerprint: $f:$n: $(echo "$line" | sed 's/^ *//' | cut -c1-110)"
    done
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

n=$(wc -l < "$W")
echo "== Goal board: $n warnings"
[ "$1" = --strict ] && [ "$n" != 0 ] && { echo "FAIL: the kitchen's gate is closed until the board is clean"; exit 1; }
exit 0
