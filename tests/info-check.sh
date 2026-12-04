#!/bin/sh
# Info 10/10 (the Council, 4 Dec): every page of FATE and the Start panel, and every part of GOLEM2.0, has its
# hand-written Info, with every required piece, and it was checked against the code it describes.
#   - every page: recipe/info/pages.txt has its simple, common and note lines, and a stamp (the fingerprint of the
#     page's code when its Info was last looked at);
#   - every part: recipe/info/components.txt has How to use, Keys and Most common (simple), and How it works,
#     Settings, Files, Truth log, Limits and known problems, Troubleshooting, Code and tests (deep); its files
#     exist; its stamp matches them.
# A page's or part's code changed and its Info wasn't looked at again: FAIL (the goal board stops the cook).
# After updating the words: sh tests/info-check.sh --restamp
# Prints "FAIL: ..." lines (tests/board.sh turns them into gate failures) and an OK line.
cd "$(dirname "$0")/../recipe" || exit 1
P=info/pages.txt; C=info/components.txt; bad=0
fail() { echo "FAIL: $*"; bad=$((bad + 1)); }
block() {   # block FILE ID -> the page's show and do code
    awk -v id="$2" '
        index($0, id ".show)") == 1 || index($0, id ".do)") == 1 {on=1; print; next}
        on && /^[a-z0-9+*-]+\.(show|do)\)/ {on=0}
        on && /^esac/ {on=0}
        on {print}' "$1"
}
fp() { sha256sum | cut -c1-12; }
field() { awk -v id="$2" -v k="$3" '/^=== /{on=($2==id); next} on && index($0, k ": ")==1 {print substr($0, length(k) + 3); exit}' "$1"; }
restamp() {   # restamp FILE ID STAMP
    awk -v id="$2" -v st="$3" '/^=== /{on=($2==id)} on && /^stamp: /{print "stamp: " st; next} {print}' "$1" > "$1.new" && mv "$1.new" "$1"
}
pages=0
for SRC in panel/pages panel/start-pages; do
    for id in $(sed -n '/^if \[ "$page" = index \]; then/,/^\(EOF\|X\)$/p' "$SRC" | grep '|' | grep -v '^#' | cut -d'|' -f3); do
        pages=$((pages + 1))
        grep -q "^=== $id\$" "$P" || { fail "page $id has no hand-written Info in recipe/info/pages.txt"; continue; }
        for k in simple common note; do [ -n "$(field "$P" "$id" $k)" ] || fail "page $id's Info has no $k line"; done
        now=$(block "$SRC" "$id"; [ "${id#set-}" != "$id" ] && block "$SRC" 'set-*')
        now=$(printf '%s\n' "$now" | fp)
        if [ "$1" = --restamp ]; then restamp "$P" "$id" "$now"
        elif [ "$(field "$P" "$id" stamp)" != "$now" ]; then fail "page $id's code changed since its Info was checked (look at its words in recipe/info/pages.txt, then --restamp)"; fi
    done
done
parts=0
for c in $(grep '^=== ' "$C" | cut -d' ' -f2); do
    parts=$((parts + 1))
    text=$(awk -v id="$c" '/^=== /{on=($2==id); next} on' "$C")
    for h in "How to use:" "Keys:" "Most common:" "# How it works" "# Settings" "# Files" "# Truth log" "# Limits and known problems" "# Troubleshooting" "# Code and tests"; do
        printf '%s\n' "$text" | grep -q "^$h" || fail "part $c's Info has no \"$h\""
    done
    files=$(field "$C" "$c" files); [ -n "$files" ] || { fail "part $c names no code files"; continue; }
    for f in $files; do [ -e "../$f" ] || fail "part $c names $f, which doesn't exist"; done
    now=$(for f in $files; do cat "../$f" 2>/dev/null; done | fp)
    if [ "$1" = --restamp ]; then restamp "$C" "$c" "$now"
    elif [ "$(field "$C" "$c" stamp)" != "$now" ]; then fail "part $c's code changed since its Info was checked (look at its words in recipe/info/components.txt, then --restamp)"; fi
done
[ "$1" = --restamp ] && { echo "Stamps written: $pages pages, $parts parts."; exit 0; }
[ $bad = 0 ] && echo "OK: every page and part has its Info; the Info is up to date with its code ($pages pages, $parts parts)"
[ $bad = 0 ]
