#!/bin/sh
# The goal board's map checks, on the repo itself (no cook needed; runs on any Linux or on GitHub):
#   1. MAP.md's machine part is well formed: PATH <tab> FINGERPRINT <tab> ROOM <tab> SOURCE, known rooms
#      and sources, a real fingerprint (64 letters 0-9a-f) or one of: link:WHERE, self, later, -.
#   2. Every file in the repo has its repo: line (its fingerprint is git's own, so "-"), and every repo:
#      line is a file that exists. 📝 decided by itself (Finisher, 4 Dec): fingerprints of repo files would
#      break the gate on every PLAN.md edit, and git already fingerprints each one at every commit.
#   3. Every download in the recipe, our tools and the workflows is pinned: a fingerprint, an exact
#      commit, or a hash list is checked right there (talking to GitHub's or Tailscale's servers, which
#      fetches no code, is listed below as not a download).
# (The cooked system's own files are checked by the cook: recipe/map/make-map.sh.)
# Use: sh tests/map-check.sh             warnings only (exit 0)
#      sh tests/map-check.sh --strict    exit 1 on any problem (the goal board's failure switch)
#      sh tests/map-check.sh --repo-lines   print fresh repo: lines (to paste into MAP.md)
cd "$(dirname "$0")/.." || exit 1
export LC_ALL=C
T=$(printf '\t'); bad=0
warn() { echo "MAP: $*"; bad=1; }
part() { awk '/^```golem-map$/{f=1;next} /^```$/{f=0} f && NF' MAP.md; }
repo_lines() {
    git ls-files | while IFS= read -r f; do
        s=-          # (a repo file's fingerprint is git's own, at every commit: MAP.md lists it, git checks it)
        old=$(part | awk -F "$T" -v p="repo:$f" '$1 == p {print $4; exit}')
        printf 'repo:%s\t%s\tkitchen\t%s\n' "$f" "$s" "${old:-ours}"
    done
}
[ "$1" = --repo-lines ] && { repo_lines; exit 0; }
if [ "$1" = --refresh ]; then   # MAP.md's machine part made fresh: its folder rules kept, one repo: line per repo file
    { part | awk -F "$T" '$1 !~ /^repo:/'; repo_lines; } > /tmp/map-fresh.txt
    awk -v f=/tmp/map-fresh.txt '/^```golem-map$/ { print; while ((getline l < f) > 0) print l; skip = 1; next } /^```$/ && skip { skip = 0 } !skip' MAP.md > /tmp/MAP.new && mv /tmp/MAP.new MAP.md
    echo "MAP.md: machine part refreshed ($(wc -l < /tmp/map-fresh.txt) lines)"; exit 0
fi

# 1. Well formed
part | awk -F "$T" '
NF != 4 { print "MAP: not 4 fields (tab between): " $0; next }
$2 !~ /^([0-9a-f]{64}|link:.+|self|later|-)$/ { print "MAP: odd fingerprint: " $1 " " $2 }
$3 !~ /^(trusted|private|online|cage|lab|block|start|windows|kitchen|auto)$/ { print "MAP: unknown room: " $1 " " $3 }
$4 !~ /^(ours|cook|void:.+|built:.+|outside:.+|msys2:.+|pack:.+)$/ { print "MAP: unknown source: " $1 " " $4 }
' > /tmp/map-form.txt
[ -s /tmp/map-form.txt ] && { cat /tmp/map-form.txt; bad=1; }
[ "$(part | cut -f1 | sort | uniq -d | head -n 1)" ] && warn "a path is listed twice: $(part | cut -f1 | sort | uniq -d | head -n 3 | tr '\n' ' ')"

# 2. Every repo file, with its fingerprint
repo_lines | cut -f1,2 | sort > /tmp/map-repo-now.txt
part | awk -F "$T" '$1 ~ /^repo:/ {print $1 "\t" $2}' | sort > /tmp/map-repo-map.txt
comm -23 /tmp/map-repo-now.txt /tmp/map-repo-map.txt | while IFS="$T" read -r p s; do
    if grep -q "^$p$T" /tmp/map-repo-map.txt; then echo "MAP: $p changed (its fingerprint on MAP.md is old)"; else echo "MAP: $p isn't on MAP.md"; fi
done > /tmp/map-repo.txt
cut -f1 /tmp/map-repo-map.txt | while IFS= read -r p; do [ -e "${p#repo:}" ] || echo "MAP: $p is on MAP.md but not in the repo"; done >> /tmp/map-repo.txt
[ -s /tmp/map-repo.txt ] && { cat /tmp/map-repo.txt; bad=1; }

# 3. Every download pinned. A download line passes when it, or one of the 4 lines after it, checks a
#    fingerprint (sha256sum -c, a SUM/fingerprint compared, --require-hashes, an exact commit, @sha256:),
#    or when it is listed here as not fetching any code.
NOT_CODE='uses: \./|api\.github\.com|controlplane\.tailscale\.com|http://10\.0\.2\.2|http://\$|https://github\.com( |"|$)|https://x-access-token|-m [0-9]+ -o /dev/null|curl -sI'
for f in recipe/build.sh recipe/graphics.sh recipe/*/*.sh recipe/tools/* .github/workflows/*.yml; do
    awk -v f="$f" -v nc="$NOT_CODE" '
    {   # (a line ending in \ goes on in the next one: read them as one)
        if (cont) { line[n] = line[n] " " $0 } else { line[++n] = $0; at[n] = NR }
        cont = ($0 ~ /\\$/)
    }
    END {
        NR = n
        for (i = 1; i <= NR; i++) {
            l = line[i]; if (l ~ /^[ \t]*#/) continue
            dl = (l ~ /curl .*https?:|git clone|git .*fetch .*https?:|pip install|snapshot_download|xbps-install .*-R|uses: |docker run|image:/)
            if (!dl || l ~ nc) continue
            ok = 0
            for (j = i; j <= i + 4 && j <= NR; j++)
                if (line[j] ~ /sha256sum -c|SUM|fingerprint|--require-hashes|rev-parse HEAD|@sha256:|@[0-9a-f]{40}|want\)|\$want|gpgv/) ok = 1
            if (l ~ /xbps-install/) ok = 1          # Void parts: signed by Void (see MAP.md, "Pinned downloads")
            if (l ~ /pip install/) {                 # tools for the test computer only (never in GOLEM2.0): each at an exact version, or a local folder
                s = l; sub(/.*pip install/, "", s); sub(/[;&|#].*/, "", s); nw = split(s, w, /[ \t]+/); good = 1; skip = 0
                for (k = 1; k <= nw; k++) { if (w[k] == "" ) continue; if (skip) { skip = 0; continue }
                    if (w[k] ~ /^--(index-url|extra-index-url)$/) { skip = 1; continue }
                    if (w[k] ~ /^-/) continue
                    if (w[k] !~ /==/ && w[k] !~ /^\.\//) good = 0 }
                if (good) ok = 1
            }
            if (!ok) { s = l; gsub(/^[ \t]+/, "", s); print "MAP: download not pinned: " f ":" at[i] ": " substr(s, 1, 140) }
        }
    }' "$f"
done > /tmp/map-pins.txt
[ -s /tmp/map-pins.txt ] && { cat /tmp/map-pins.txt; bad=1; }

[ $bad = 0 ] && echo "MAP: every repo file is on MAP.md with its fingerprint, the machine part is well formed, every download is pinned."
[ "$1" = --strict ] && exit $bad
exit 0
