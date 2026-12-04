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
[ -x "$BB" ] || { echo "No static toolbox for the cage"; exit 1; }
for a in sh mount umount mkdir cat ls echo insmod ip udhcpc poweroff sync base64 tar sleep cp rm dmesg tr grep chmod; do ln -s busybox "$W/bin/$a"; done
# The drivers a pretend computer needs (disks, network, the disk's format), in the order they load.
modprobe -d "$ROOT" -S "$KV" -a --show-depends virtio_pci virtio_blk virtio_net ext4 2>/dev/null \
  | sed -n 's/^insmod \([^ ]*\).*/\1/p' | awk '!seen[$0]++' > /tmp/cage-mods
: > "$W/lib/modules/order"
while read -r m; do
    n=$(basename "$m"); n=${n%.zst}; n=${n%.xz}
    case "$m" in *.zst) zstd -qdc "$m" > "$W/lib/modules/$n" ;; *.xz) xz -dc "$m" > "$W/lib/modules/$n" ;; *) cp "$m" "$W/lib/modules/$n" ;; esac
    echo "$n" >> "$W/lib/modules/order"
done < /tmp/cage-mods
for m in virtio_pci virtio_blk virtio_net ext4; do     # (each one there, or built into the kernel)
    grep -qx "$m.ko" "$W/lib/modules/order" || grep -q "/$m.ko" "$ROOT/usr/lib/modules/$KV/modules.builtin" \
        || { echo "The cage's driver $m is missing"; exit 1; }; done
cp "$(dirname "$0")/cage-init" "$W/init"; chmod +x "$W/init"
# Proof it starts: run the cage's own shell inside its files, as the kernel will.
chroot "$W" /bin/sh -c 'echo cage-ok' | grep -q cage-ok || { echo "The cage's tiny Linux can't run its shell"; exit 1; }
(cd "$W" && find . | cpio -o -H newc --quiet | gzip -9) > "$ROOT/usr/local/lib/golem/cage-initramfs.img"
echo "Cage starter pack: $(du -k "$ROOT/usr/local/lib/golem/cage-initramfs.img" | cut -f1) KB, drivers: $(tr '\n' ' ' < "$W/lib/modules/order")"
# Proof a cage really starts: boot it once here (no KVM in the kitchen, so slowly) and run one command.
xbps-install -y glib pixman libslirp >/dev/null 2>&1 || true
rm -f /tmp/cage-disk.img; dd if=/dev/zero of=/tmp/cage-disk.img bs=1M count=0 seek=64 2>/dev/null
mkfs.ext4 -q /tmp/cage-disk.img
CMD=$(printf 'echo cage-%s; echo kept > /home/mark' 'works' | base64 -w 0)
timeout 600 "$ROOT/usr/local/bin/qemu-system-x86_64" -machine pc,accel=tcg -m 512 -smp 1 -nographic -no-reboot -vga none \
    -L "$ROOT/usr/local/share/qemu" -kernel "$(ls "$ROOT"/boot/vmlinuz-* | head -n1)" -initrd "$ROOT/usr/local/lib/golem/cage-initramfs.img" \
    -append "console=ttyS0 quiet panic=1 golem.name=test golem.cmd=$CMD" \
    -drive file=/tmp/cage-disk.img,format=raw,if=virtio -nic none </dev/null > /tmp/cage-boot.txt 2>&1 || true
CMD2=$(printf 'cat /home/mark; ip addr show eth0 | grep -q "inet " && echo cage-online' | base64 -w 0)
timeout 600 "$ROOT/usr/local/bin/qemu-system-x86_64" -machine pc,accel=tcg -m 512 -smp 1 -nographic -no-reboot -vga none \
    -L "$ROOT/usr/local/share/qemu" -kernel "$(ls "$ROOT"/boot/vmlinuz-* | head -n1)" -initrd "$ROOT/usr/local/lib/golem/cage-initramfs.img" \
    -append "console=ttyS0 quiet panic=1 golem.name=test golem.net=on golem.cmd=$CMD2" \
    -drive file=/tmp/cage-disk.img,format=raw,if=virtio -netdev user,id=n0 -device virtio-net-pci,netdev=n0,romfile= </dev/null > /tmp/cage-boot2.txt 2>&1 || true
if grep -q "cage-works" /tmp/cage-boot.txt && grep -q "== CAGE DONE ==" /tmp/cage-boot.txt && grep -q "kept" /tmp/cage-boot2.txt && grep -q "cage-online" /tmp/cage-boot2.txt; then
    echo "Cage tried in the kitchen: it started, ran a command, kept its disk, went online when allowed, and switched off."
else
    tail -n 30 /tmp/cage-boot.txt; tail -n 15 /tmp/cage-boot2.txt; echo "A cage didn't start (or keep its disk) in the kitchen"; exit 1
fi
