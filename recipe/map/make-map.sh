#!/bin/sh
# Kitchen only (never on GOLEM2.0): the Mask's built-in map, filled in by the cook.
# It walks every file the cook made (the system room, the start room's pieces, the letterbox's Golem Key
# app, Echo's and GADA's separate downloads), takes each file's fingerprint (SHA-256), and writes one line
# per file in MAP.md's machine part:   PATH <tab> FINGERPRINT <tab> ROOM <tab> SOURCE
# Room and source come from MAP.md: its own line, or the folder rule ("FOLDER/*") that holds it (room "auto"
# and source "cook" mean: worked out from where the file is and which Void part brought it). A file in
# neither is reported (and stops the cook with MAP_STRICT=1, the kitchen's gate).
# It changes nothing on the system except putting the filled-in MAP.md at /usr/local/share/golem/MAP.md.
# Reports (warnings for now; failures when MAP_STRICT=1, the goal board's switch):
#   - files cooked but not on MAP.md          - MAP.md lines for files the cook didn't make
#   - files whose fingerprint differs from the one on MAP.md
# Use: make-map.sh ROOT OUT MAP.md OWNERS KEYDIR EFI
#   OWNERS: "PATH<tab>PART" lines (which Void part brought each file), written before the parts records go
#   KEYDIR: the letterbox's Golem Key folder (/tmp/key);  EFI: the boot menu file (BOOTX64.EFI)
set -e
export LC_ALL=C
ROOT=$1; OUT=$2; MAPMD=$3; OWNERS=$4; KEY=$5; EFI=$6
W=/tmp/map-work; rm -rf "$W"; mkdir -p "$W"
T=$(printf '\t')

# 1. MAP.md's machine part as it is now (between ```golem-map and ```).
awk '/^```golem-map$/{f=1;next} /^```$/{f=0} f && NF' "$MAPMD" > "$W/old.txt"

# 2. Every file, with its fingerprint (a shortcut gets link:WHERE-IT-POINTS).
fps() {   # fps DIR PREFIX : fingerprints of everything under DIR, paths written as PREFIX/relative
    (cd "$1" && find . -type f ! -path ./usr/local/lib/golem/system.sha256 ! -path ./usr/local/share/golem/MAP.md -print0 \
        | sort -z | xargs -0 -r sha256sum) | awk -v p="$2" -v OFS="$T" '{f=$0; sub(/^[0-9a-f]+  \.\//,"",f); print p "/" f, $1}'
    (cd "$1" && find . -type l | sort | while IFS= read -r l; do printf '%s/%s\tlink:%s\n' "$2" "${l#./}" "$(readlink "$l")"; done)
}
fps "$ROOT" "" > "$W/new.txt"
printf '/usr/local/lib/golem/system.sha256\tself\n/usr/local/share/golem/MAP.md\tself\n' >> "$W/new.txt"
# The start room (outside the lock): the boot menu, each room's kernel and starter pack, the list's fingerprint.
printf 'start:/EFI/BOOT/BOOTX64.EFI\t%s\n' "$(sha256sum "$EFI" | cut -d' ' -f1)" >> "$W/new.txt"
printf 'start:/golem/a/vmlinuz\t%s\n' "$(sha256sum "$(readlink -f "$ROOT/boot/vmlinuz")" | cut -d' ' -f1)" >> "$W/new.txt"
printf 'start:/golem/a/initramfs.img\t%s\n' "$(sha256sum "$(readlink -f "$ROOT/boot/initramfs.img")" | cut -d' ' -f1)" >> "$W/new.txt"
printf 'start:/golem/a.sum\tself\n' >> "$W/new.txt"
# The letterbox (Windows can open it): the Golem Key app. README.TXT is written after the map.
fps "$KEY" "box:" >> "$W/new.txt"
printf 'box:/README.TXT\tlater\n' >> "$W/new.txt"
# Echo's and GADA's separate downloads, where they land on the laptop (fetched later, after my yes).
for pack in echo-pack:/home/.echo/engine gada-pack:/home/.gada/pack; do
    n=${pack%%:*}; d=$W/$n; mkdir -p "$d"; xz -dc "$OUT/$n.tar.xz" | tar -x -C "$d"; fps "$d" "${pack#*:}" >> "$W/new.txt"
done
sort -t "$T" -k1,1 -u "$W/new.txt" > "$W/new.sorted"

# 3. Room and source: from MAP.md if it's there, else a first guess.
awk -F "$T" -v OFS="$T" -v owners="$OWNERS" -v old="$W/old.txt" '
BEGIN {
    while ((getline l < owners) > 0) { split(l, a, "\t"); own[a[1]] = a[2] }
    while ((getline l < old) > 0)    { split(l, a, "\t"); room[a[1]] = a[3]; src[a[1]] = a[4] }
}
function guess_src(p) {
    if (p in own) return "void:" own[p]
    if (p ~ /^\/usr\/local\/(bin\/qemu|share\/qemu\/)/) return "built:qemu"
    if (p ~ /^\/usr\/local\/bin\/(busybox|init|getty|login|sh|passwd|reboot|poweroff)$/) return "built:busybox"
    if (p ~ /^\/usr\/local\/(lib|share)\/golem\/(system\.sha256|MAP\.md|cage-initramfs\.img|where\.db\.xz|where\.version|echo-pack\.sha256|gada-pack\.sha256)$/) return "cook"
    if (p ~ /^\/usr\/local\/lib\/golem\/blocklist\.gz$/) return "outside:stevenblack-hosts"
    if (p ~ /^\/usr\/local\/(lib\/golem|bin)\//) return "ours"
    if (p ~ /^\/usr\/local\/lib\/libSDL3/) return "built:sdl"
    if (p ~ /^\/usr\/local\/(lib|share\/drirc\.d)\//) return "built:mesa"
    if (p ~ /^\/home\/\.echo\/engine\//) return "built:llama.cpp+whisper.cpp"
    if (p ~ /^\/home\/\.gada\/pack\//) return "pack:gada (void:git, void:clang-tools-extra, built:gdb)"
    if (p ~ /^box:\/golem-key\/engine\//) return "msys2:qemu"
    if (p ~ /^\/usr\/local\/share\/golem\//) return "outside:fonts"
    return "cook"
}
function guess_room(p) {
    if (p ~ /qemu|cage-initramfs/) return "cage"
    if (p ~ /^\/usr\/local\/lib\/golem\/lab\//) return "lab"
    if (p ~ /^\/home\/\.echo\//) return "private"
    if (p ~ /^box:/) return "windows"
    if (p ~ /^start:/) return "start"
    return "trusted"
}
function rule(p,   q) {   # the longest folder rule ("FOLDER/*") on MAP.md that holds this file, or ""
    q = p
    while (q ~ /\//) { sub(/\/[^\/]*$/, "", q); if ((q "/*") in room) return q "/*"; if (q == "" || q ~ /:$/) break }
    if (p ~ /^[a-z]+:/) { q = p; sub(/:.*/, ":/*", q); if (q in room) return q }
    return ""
}
{   p = $1; r = ""; s = ""
    if (p in room) { r = room[p]; s = src[p] }
    else if ((k = rule(p)) != "") { r = room[k]; s = src[k]; print p > covered }
    else print p > unruled
    if (r == "" || r == "auto") r = guess_room(p)
    if (s == "" || s == "cook") s = guess_src(p)
    print p, $2, r, s }
' covered="$W/covered" unruled="$W/unruled" "$W/new.sorted" > "$OUT/map-cooked.txt"
touch "$W/covered" "$W/unruled"

# 4. What differs from MAP.md (repo: lines are the kitchen'"'"'s own files and rules end in /*: both skipped).
awk -F "$T" '$1 !~ /^repo:/ && $1 !~ /\/\*$/ {print $1 "\t" $2}' "$W/old.txt" | sort -t "$T" -k1,1 > "$W/old.pf"
cut -f1,2 "$OUT/map-cooked.txt" > "$W/new.pf"
cut -f1 "$W/old.pf" > "$W/old.p"; cut -f1 "$W/new.pf" > "$W/new.p"
sort -u "$W/unruled" > "$W/unmapped"                    # (cooked, but neither on MAP.md nor in one of its folder rules)
comm -23 "$W/old.p" "$W/new.p" > "$W/gone"
join -t "$T" "$W/old.pf" "$W/new.pf" | awk -F "$T" '$2 != $3 && $2 != "self" && $2 != "later" {print $1 "  (map " substr($2,1,12) ", cooked " substr($3,1,12) ")"}' > "$W/changed"
echo "The map: $(wc -l < "$OUT/map-cooked.txt") files cooked; $(wc -l < "$W/unmapped") not on MAP.md yet; $(wc -l < "$W/gone") on MAP.md but not cooked; $(wc -l < "$W/changed") with a different fingerprint"
[ -s "$W/unmapped" ] && { echo "  Not on MAP.md yet (first 40):"; head -n 40 "$W/unmapped" | sed 's/^/    /'; }
[ -s "$W/gone" ]     && { echo "  On MAP.md but not cooked (first 40):"; head -n 40 "$W/gone" | sed 's/^/    /'; }
[ -s "$W/changed" ]  && { echo "  Different fingerprint (first 40; a Void part updated by the shop, or our code changed):"; head -n 40 "$W/changed" | sed 's/^/    /'; }

# 5. The whole cooked map into the cook's log (so the Mapper can read it back into MAP.md), and the filled
#    MAP.md into the system: the Mask's built-in map.
echo "== THE COOKED MAP BEGINS"; sed 's/^/MAP|/' "$OUT/map-cooked.txt"; echo "== THE COOKED MAP ENDS"
mkdir -p "$ROOT/usr/local/share/golem"
awk -v cooked="$OUT/map-cooked.txt" -v old="$W/old.txt" '
/^```golem-map$/ { print; while ((getline l < old) > 0) if (l ~ /^repo:/ || l ~ /\/\*\t/) print l
                   while ((getline l < cooked) > 0) print l; skip = 1; next }
/^```$/ && skip { skip = 0 }
!skip' "$MAPMD" > "$ROOT/usr/local/share/golem/MAP.md"
chmod 644 "$ROOT/usr/local/share/golem/MAP.md"
if [ "${MAP_STRICT:-0}" = 1 ] && { [ -s "$W/unmapped" ] || [ -s "$W/gone" ] || [ -s "$W/changed" ]; }; then
    echo "The map doesn't match the cook (MAP_STRICT=1): stopping."; exit 1
fi
rm -rf "$W"
