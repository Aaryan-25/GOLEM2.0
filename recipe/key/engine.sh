#!/bin/sh
# The Golem Key app's engine: QEMU for Windows, ready-made from MSYS2's parts shop (for now;
# the Keeper swaps in a self-built one later). Run by build.sh while cooking; never on GOLEM2.0.
#
# How every download is checked (the chain of fingerprints):
#   1. MSYS2's signing keys come from their keyring at one exact version (KEYRING_COMMIT),
#      and must match KEYRING_SHA256 below.
#   2. The shop's list (ucrt64.db) must carry a valid signature by those keys.
#   3. Each package must match the fingerprint (SHA-256) written in that signed list.
# Only the engine is kept: qemu-system-x86_64w.exe (no console window), qemu-img.exe, and
# the helper files (DLLs) they actually name, found by reading the programs themselves.
# Output: $1/ (the engine folder), and a list of every package used: $2 (engine-received.txt).
set -e
DEST=$1; LIST=$2
SHOP=https://repo.msys2.org/mingw/ucrt64
KEYRING_COMMIT=5d249077a0cfeec9dbf51515e5e01da413d28859
KEYRING_SHA256=1257d4ccc536c53333445a618039af4c3ea3f56b96601de9af89151ea529c19a
P=mingw-w64-ucrt-x86_64-
W=/tmp/key-work; rm -rf "$W"; mkdir -p "$W/pkgs" "$W/all" "$DEST"
cd "$W"

echo "-- 1. MSYS2's signing keys (pinned)"
curl -sSfL -o msys2.gpg "https://raw.githubusercontent.com/msys2/MSYS2-keyring/$KEYRING_COMMIT/msys2.gpg"
echo "$KEYRING_SHA256  msys2.gpg" | sha256sum -c -
gpg -q --batch --dearmor -o keys.gpg msys2.gpg 2>/dev/null || cp msys2.gpg keys.gpg

echo "-- 2. The shop's signed list"
curl -sSfL -o ucrt64.db     "$SHOP/ucrt64.db"
curl -sSfL -o ucrt64.db.sig "$SHOP/ucrt64.db.sig"
gpgv --keyring "$W/keys.gpg" ucrt64.db.sig ucrt64.db
mkdir db; tar -xf ucrt64.db -C db

field() { sed -n "/^%$2%\$/,/^\$/p" "$1/desc" | sed '1d;/^$/d'; }
# name -> folder of its description, plus what each package "provides"
for d in db/*/; do
    n=$(sed -n '/^%NAME%$/{n;p;q}' "$d/desc"); echo "$n ${d%/}" >> names.txt
    sed -n '/^%PROVIDES%$/,/^$/p' "$d/desc" | sed '1d;/^$/d;s/[<>=].*//' | while read -r v; do echo "$v ${d%/}"; done >> names.txt
done

echo "-- 3. QEMU and everything it needs"
: > todo.txt; echo "${P}qemu" > want.txt
while [ -s want.txt ]; do
    : > next.txt
    while read -r w; do
        grep -qxF "$w" todo.txt && continue
        d=$(awk -v w="$w" '$1==w {print $2; exit}' names.txt)
        [ -n "$d" ] || { echo "   (no package for $w, skipped)"; echo "$w" >> todo.txt; continue; }
        echo "$w" >> todo.txt
        n=$(field "$d" NAME); grep -qxF "$n" todo.txt || echo "$n" >> todo.txt
        echo "$d" >> dirs.txt
        field "$d" DEPENDS | sed 's/[<>=].*//' >> next.txt
    done < want.txt
    sort -u next.txt > want.txt
done
sort -u dirs.txt > pick.txt
echo "   $(wc -l < pick.txt) packages"

: > "$LIST"
while read -r d; do
    f=$(field "$d" FILENAME); s=$(field "$d" SHA256SUM)
    curl -sSfL -o "pkgs/$f" "$SHOP/$f"
    echo "$s  pkgs/$f" | sha256sum -c - >/dev/null || { echo "FINGERPRINT MISMATCH: $f"; exit 1; }
    echo "$f  sha256=$s" >> "$LIST"
    tar --zstd -xf "pkgs/$f" -C all ucrt64 2>/dev/null || true
done < pick.txt

echo "-- 4. Keep only the engine and the helper files it names"
B=all/ucrt64/bin
cp "$B/qemu-system-x86_64w.exe" "$B/qemu-img.exe" "$DEST/"
: > kept.txt
changed=1
while [ "$changed" = 1 ]; do
    changed=0
    for f in "$DEST"/*.exe "$DEST"/*.dll; do
        [ -f "$f" ] || continue
        for dll in $(grep -aoiE '[a-z0-9_+.-]+\.dll' "$f" | sort -u); do
            src=$(ls "$B" | grep -ixF "$dll" | head -n1) || true
            [ -n "$src" ] && [ ! -f "$DEST/$src" ] && { cp "$B/$src" "$DEST/"; changed=1; }
        done
    done
done
# Firmware the pretend computer needs: UEFI (to start the pendrive's boot menu) and the screen.
mkdir -p "$DEST/share"
for f in edk2-x86_64-code.fd edk2-i386-vars.fd vgabios-stdvga.bin kvmvapic.bin efi-virtio.rom; do
    cp "all/ucrt64/share/qemu/$f" "$DEST/share/" 2>/dev/null || echo "   (no $f)"
done
echo "   engine: $(ls "$DEST" | wc -l) files, $(du -sm "$DEST" | cut -f1) MB"
rm -rf "$W"
