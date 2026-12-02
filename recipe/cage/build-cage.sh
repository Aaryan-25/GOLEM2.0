#!/bin/sh
# While cooking: the tiny Linux that runs inside a cage: GOLEM2.0's own kernel and a small starter
# pack made only of the toolbox (BusyBox), the few drivers a pretend computer needs, and cage-init.
# Nothing of yours is ever in it.
# Use: build-cage.sh ROOT BUSYBOX   writes ROOT/usr/local/lib/golem/cage-initramfs.img
set -e
ROOT=$1; BB=$2
KV=$(ls "$ROOT/usr/lib/modules" | head -n1)
W=/tmp/cage-root; rm -rf "$W"; mkdir -p "$W/bin" "$W/proc" "$W/sys" "$W/dev" "$W/home" "$W/tmp" "$W/lib/modules"
cp "$BB" "$W/bin/busybox"
# (the toolbox uses the system's C library: it goes in too, at the same places)
# (asked of the dynamic loader itself: "ldd" is a bash script, and the kitchen may have no bash)
LIBS=$(/lib64/ld-linux-x86-64.so.2 --list "$BB" | grep -o '/[^ ]*')
[ -n "$LIBS" ] || { echo "Couldn't find what the toolbox needs"; exit 1; }
mkdir -p "$W/lib64" "$W/usr/lib"
for lib in $LIBS; do mkdir -p "$W$(dirname "$lib")"; cp -L "$lib" "$W$lib"
    n=$(basename "$lib"); [ -e "$W/lib64/$n" ] || cp -L "$lib" "$W/lib64/$n"; [ -e "$W/usr/lib/$n" ] || cp -L "$lib" "$W/usr/lib/$n"; done
for a in sh mount umount mkdir cat ls echo insmod ip udhcpc poweroff sync base64 tar sleep cp rm dmesg; do ln -s busybox "$W/bin/$a"; done
# The drivers a pretend computer needs (disks, network, the disk's format), in the order they load.
modprobe -d "$ROOT" -S "$KV" --show-depends virtio_pci virtio_blk virtio_net ext4 2>/dev/null \
  | sed -n 's/^insmod \([^ ]*\).*/\1/p' | awk '!seen[$0]++' > /tmp/cage-mods
: > "$W/lib/modules/order"
while read -r m; do
    n=$(basename "$m"); n=${n%.zst}; n=${n%.xz}
    case "$m" in *.zst) zstd -qdc "$m" > "$W/lib/modules/$n" ;; *.xz) xz -dc "$m" > "$W/lib/modules/$n" ;; *) cp "$m" "$W/lib/modules/$n" ;; esac
    echo "$n" >> "$W/lib/modules/order"
done < /tmp/cage-mods
cp "$(dirname "$0")/cage-init" "$W/init"; chmod +x "$W/init"
# Proof it starts: run the cage's own shell inside its files, as the kernel will.
chroot "$W" /bin/sh -c 'echo cage-ok' | grep -q cage-ok || { echo "The cage's tiny Linux can't run its shell"; exit 1; }
(cd "$W" && find . | cpio -o -H newc --quiet | gzip -9) > "$ROOT/usr/local/lib/golem/cage-initramfs.img"
echo "Cage starter pack: $(du -k "$ROOT/usr/local/lib/golem/cage-initramfs.img" | cut -f1) KB, drivers: $(tr '\n' ' ' < "$W/lib/modules/order")"
