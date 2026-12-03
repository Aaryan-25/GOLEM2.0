#!/bin/sh
# Which parts of the virtual-laptop test do these changed files touch? (file names on stdin, one per line;
# prints the parts, one per line; "all" if any file isn't in tests/parts-map.txt). Used by check.yml.
map="$(dirname "$0")/parts-map.txt"
while IFS= read -r f; do
    [ -n "$f" ] || continue
    hit=all
    while read -r pat parts; do
        case "$pat" in ''|'#'*) continue ;; esac
        # shellcheck disable=SC2254  # (the pattern is meant to match like a file name)
        case "$f" in $pat) hit=$parts; break ;; esac
    done < "$map"
    for p in $hit; do echo "$p"; done
done | sort -u | grep -vx none
exit 0       # (nothing touched is fine: then no part needs to run)
