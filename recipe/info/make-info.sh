#!/bin/sh
# Kitchen only: writes the Info (key I) for every page of FATE and the Start panel, every tab, and every
# part of GOLEM2.0, in two layers: simple and deep (the Council, 3 Dec evening).
# Made from what's really there: each page's rows and their help (panel/pages, panel/start-pages), the
# settings each one uses (settings/settings.txt), the programs it calls and the files it touches (with
# MAP.md's words), the tests that prove it (tests/drive.py), its version history (info-history.txt),
# and the hand-written parts (info/components.txt).
# Use: make-info.sh OUTDIR
# (no set -e: a page with nothing to say still gets its Info)
OUT=$1; mkdir -p "$OUT"
comp() {   # comp ID simple|deep -> that part of components.txt
    awk -v id="$1" -v part="$2" '/^=== /{on=($2==id); next} on && /^simple:$/{p=(part=="simple"); next} on && /^deep:$/{p=(part=="deep"); next} on && p' info/components.txt
}
which_comp() {
    case "$1" in
    lantern|live|phone|wifi|cloud) echo lantern ;; claude) echo system ;; bluetooth) echo bluetooth ;; truth|running) echo mask ;; map) echo map ;;
    mods) echo mods ;; exts|echoext) echo extensions ;; set-speed) echo guard ;; set-*) echo settings ;;
    echochat|echos|brains|echoperm|echorules|diaries|compare|echoact|echousage|echosaves) echo echo ;;
    lab) echo lab ;; gada) echo gada ;; update|saves|install|password|memories|startup|storage|about|slumber) echo system ;;
    power|sound|keys|drivers|devices|printing|clock|brightness|battery|keyboard|allkeys) echo laptop ;;
    face|bw|animations|textsize|nightlight|alert|keylight|looks) echo look ;; *) echo "" ;;
    esac
}
hand() {   # hand ID simple|common|note -> the page's hand-written words (info/pages.txt)
    awk -v id="$1" -v k="$2" '/^=== /{on=($2==id); next} on && index($0, k ": ")==1 {print substr($0, length(k) + 3)}' info/pages.txt
}
block() {   # block FILE ID -> the lines of that page's show and do parts
    awk -v id="$2" '
        $0 ~ "^" id "\\.(show|do)\\)" {on=1; print; next}
        on && /^[a-z0-9+*-]+\.(show|do)\)/ {on=0}
        on && /^esac/ {on=0}
        on {print}' "$1" | sed 's/^/ /'
}
first_line() { awk -v id="$2" '$0 ~ "^" id "\\.show\\)" {print NR; exit}' "$1"; }
for SRC in panel/pages panel/start-pages; do
  sed -n '/^if \[ "$page" = index \]; then/,/^\(EOF\|X\)$/p' "$SRC" | grep '|' | grep -v '^#' | while IFS='|' read -r tab name id words; do
    [ -n "$id" ] || continue
    b=$(block "$SRC" "$id"); c=$(which_comp "$id"); f="$OUT/$id.txt"
    {
    echo "simple:"
    echo "# $name ($tab)"
    hand "$id" simple
    echo "Most common: $(hand "$id" common)"
    echo "How to use: Up and Down choose a row; Enter does what the row says (each row below, with what it does)."
    printf '%s\n' "$b" | grep -oE '(row|ask|sure|secret|txt) +"[^"]*"( +"[^"]*")*' | while read -r line; do
        lab=$(echo "$line" | grep -oE '"[^"]*"' | head -n 1 | tr -d '"'); help=$(echo "$line" | grep -oE '"[^"]*"' | tail -n 1 | tr -d '"')
        case "$lab" in *'$'*) lab="(one row each)";; esac; case "$help" in *'$'*) help="";; esac
        [ -n "$lab" ] && echo "- $lab${help:+: $help}"; done | head -n 25
    echo "Keys: Q and E tabs, Up and Down move, Enter choose, Esc back, F find (pages and Info), I Info$( case "$id" in set-*) echo ", R starting value";; esac)."
    echo "deep:"
    echo "# In plain words"
    hand "$id" note
    echo "# $name: how it works, step by step"
    case "$SRC" in
    panel/pages) echo "1. When you open this page, FATE runs \"pages $id show\" as admin (FATE asked your password when it opened) and draws each line it answers as a row." ;;
    *) echo "1. When you open this page, the Start panel runs \"start-pages $id show\" (the Start panel needs no password: it can only open, sleep, restart or switch off)." ;;
    esac
    echo "2. Enter on a row runs \"$(basename "$SRC") $id do ACTION\"; what it says shows under the rows, and the page is drawn again."
    echo "3. Keys inside: Up/Down choose; Enter on an ask row lets you type a value (Enter keeps it, Esc drops it); a sure row needs Enter twice."
    k=$(printf '%s\n' "$b" | grep -oE '(get|set_|cycle) [a-z_]+' | awk '{print $2}' | sort -u)
    case "$id" in set-*) k=$(grep -v '^#' settings/settings.txt | awk -F'|' -v a="${id#set-}" '$1==a {print $2}');; esac
    if [ -n "$k" ]; then echo "# Every setting it uses (starting value, safe range, what it does)"; for s in $k; do
        l=$(grep "^[^#|]*|$s|" settings/settings.txt | head -n 1); [ -n "$l" ] && echo "- $s: start $(echo "$l" | cut -d'|' -f3), range $(echo "$l" | cut -d'|' -f4): $(echo "$l" | cut -d'|' -f5)" || echo "- $s"; done; fi
    t=$(printf '%s\n' "$b" | grep -oE '/usr/local/(bin|lib/golem)/[a-z0-9_-]+' | sort -u)
    if [ -n "$t" ]; then echo "# The programs it calls (from the map, MAP.md)"; for p in $t; do n=${p##*/}
        d=$(grep -E "^\| (tools/$n|$n)( |,|\|)" MAP.md 2>/dev/null | head -n 1 | awk -F'|' '{print $3}' | sed 's/^ *//; s/ *$//')
        echo "- $p${d:+: $d}"; done; fi
    fl=$(printf '%s\n' "$b" | grep -oE '(/etc|/home|/run|/sys|/dev|/proc)/[A-Za-z0-9_./*-]+' | sed 's/[.]$//' | sort -u | head -n 20)
    [ -n "$fl" ] && { echo "# Files it reads or writes"; printf '%s\n' "$fl" | sed 's/^/- /'; }
    echo "# What it touches"
    tch=""; printf '%s\n' "$b" | grep -q 'curl\|lantern lit\|wifi\|/usr/local/bin/update\|asus' && tch="the internet (only while the Lantern is lit); "
    printf '%s\n' "$b" | grep -q '/sys/\|/dev/' && tch="${tch}devices (through /sys and /dev); "
    printf '%s\n' "$b" | grep -q '/home/' && tch="${tch}files in the data room; "
    if [ -n "$tch" ]; then echo "$tch"; else echo "only GOLEM2.0's own settings and state."; fi
    echo "# Its room"
    case "$SRC" in panel/pages) echo "FATE's: admin after your password; what it starts keeps its own room (rooms, cages, Echos)." ;; *) echo "The Start panel's: no password, only what this page offers." ;; esac
    echo "# What it writes to the truth log"
    printf '%s\n' "$b" | grep -q 'mask\|lantern\|echoes\|golem-\|update\|room\|cage' && echo "Through the tools it calls (each one writes its own lines; SPELL > Truth log shows them)." || echo "Nothing of its own."
    echo "# Limits and known problems"
    grep "^$id|" info/limits.txt 2>/dev/null | cut -d'|' -f2- | sed 's/^/- /' || true
    grep -q "^$id|" info/limits.txt 2>/dev/null || echo "- None known yet. If something goes wrong, the truth log (SPELL > Truth log) says what happened."
    echo "# Troubleshooting (what its messages mean)"
    printf '%s\n' "$b" | grep -oE '"[^"]*(isn.t|couldn.t|Couldn.t|No |not |Not |wrong)[^"]*"' | sort -u | head -n 8 | tr -d '"' | sed 's/^/- /'
    echo "- A row that does nothing: the Red alert or the bottom of the page says why; the truth log has the details."
    echo "# Where its code is"
    echo "- recipe/$SRC, from line $(first_line "$SRC" "$id")"
    for p in $t; do [ -f "tools/${p##*/}" ] && echo "- recipe/tools/${p##*/}"; done
    echo "# The tests that prove it"
    w=$(echo "$name" | tr 'A-Z' 'a-z' | sed 's/[^a-z0-9 ]//g')
    grep -oE 'ok\(f?"[^"]*"\)' tests-drive.py 2>/dev/null | grep -i -e "$w" -e "$id" | head -n 8 | sed 's/^ok(f*"/- tests\/drive.py: /; s/")$//' || true
    grep -i -e "$w" info-history.txt >/dev/null 2>&1 && { echo "# Version history"; grep -i -e "$w" -e "pages" info-history.txt | head -n 8 | sed 's/^/- /'; }
    [ -n "$c" ] && { echo "# More: $c"; comp "$c" deep; }
    } > "$f"
  done
done
# Every part, and every tab
for c in $(grep '^=== ' info/components.txt | cut -d' ' -f2); do { echo "simple:"; comp "$c" simple; echo "deep:"; comp "$c" deep; } > "$OUT/part-$c.txt"; done
for SRC in panel/pages panel/start-pages; do
  sed -n '/^if \[ "$page" = index \]; then/,/^\(EOF\|X\)$/p' "$SRC" | grep '|' | cut -d'|' -f1 | uniq | while read -r tab; do
    f="$OUT/tab-$(echo "$tab" | tr 'A-Z ' 'a-z-').txt"
    { echo "simple:"; echo "# $tab"; echo "Its pages (Up and Down on the left, Enter or Right to go in):"
      sed -n '/^if \[ "$page" = index \]; then/,/^\(EOF\|X\)$/p' "$SRC" | grep "^$tab|" | cut -d'|' -f2 | sed 's/^/- /'
      echo "Keys: Q and E change tabs; I on a page shows that page's Info."
      echo "deep:"; echo "# $tab"; echo "Each page's own Info (I) goes deep: every setting, file, program, test and its history."
      sed -n '/^if \[ "$page" = index \]; then/,/^\(EOF\|X\)$/p' "$SRC" | grep "^$tab|" | while IFS='|' read -r a n id w; do echo "- $n: $w"; done
    } > "$f"; done
done
echo "Info written: $(ls "$OUT" | wc -l) files"
