#!/bin/sh
# Writes the Settings book (settings.md) from the one list of settings (recipe/settings/settings.txt), so the book
# can never disagree with GOLEM2.0. Run from recipe/: sh docs/make-settings.sh > docs/settings.md
# (tests/docs-check.sh fails the goal board when settings.md isn't what this makes.)
cat <<'TOP'
# Settings book
Where am I: GOLEM2.0's guides > Settings book. Back: [Start here](start.md). Words: [Glossary](glossary.md).
Every setting of GOLEM2.0: its starting value, its safe range, and what it does. Change one on TRUE NAME > Settings: AREA (R sets it back), or `golem-setting set NAME VALUE`. Your values live in /etc/golem/settings.conf and are kept by updates. Mods can't change the guards' settings (lantern_, mask_, asus_, update_, parts_send, cloud_autostart) nor the never-hang ones (the speed area).

## Contents
TOP
grep -v '^#' settings/settings.txt | cut -d'|' -f1 | awk 'NF && !seen[$0]++' | while read -r a; do echo "- [$a](#$a)"; done
grep -v '^#' settings/settings.txt | cut -d'|' -f1 | awk 'NF && !seen[$0]++' | while read -r a; do
    echo; echo "## $a"; echo "| Setting | Start | Safe range | What it does |"; echo "|---|---|---|---|"
    grep -v '^#' settings/settings.txt | awk -F'|' -v a="$a" '$1 == a { gsub(/\|/, "/", $5); printf "| %s | %s | %s | %s |\n", $2, ($3 == "" ? "(empty)" : $3), $4, $5 }'
done
