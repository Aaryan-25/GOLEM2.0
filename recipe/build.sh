#!/bin/sh
# THE RECIPE: makes golem2.img, the file you put on the pendrive.
# GitHub runs this only when you press "Run". Each step says what it does.

set -e                        # stop at the first problem
cd "$(dirname "$0")"          # work inside the recipe folder
SHOP=https://repo-default.voidlinux.org/current   # Void's parts shop
ROOT=/tmp/system-room         # the folder that becomes the system room
OUT=/tmp/out                  # where the finished files go
mkdir -p "$ROOT" "$OUT"

echo "== Step 1: get the cooking tools (used only here, never put in GOLEM2.0)"
# GRUB's tool makes the boot menu file; the others make and fill the rooms.
xbps-install -Syu xbps
xbps-install -y grub-x86_64-efi e2fsprogs dosfstools mtools xz kmod openssl

echo "== Step 2: prepare the system room"
# Trust the shop's signature (so parts can't be swapped by someone else).
mkdir -p "$ROOT/var/db/xbps/keys" "$ROOT/etc/dracut.conf.d" "$ROOT/proc" "$ROOT/sys" "$ROOT/dev"
cp /var/db/xbps/keys/* "$ROOT/var/db/xbps/keys/"
cp files/dracut.conf "$ROOT/etc/dracut.conf.d/golem.conf"
# Let the parts' own setup steps see the hardware info they need while cooking.
mount --bind /proc "$ROOT/proc"; mount --bind /sys "$ROOT/sys"; mount --bind /dev "$ROOT/dev"

echo "== Step 3: get ONLY the parts on parts.txt"
PARTS=$(sed 's/#.*//' parts.txt | tr -s ' \n' ' ')
XBPS_ARCH=x86_64 xbps-install -Sy -r "$ROOT" -R "$SHOP" $PARTS
xbps-query -r "$ROOT" -l > "$OUT/parts-received.txt"   # write down everything that arrived
rm -rf "${ROOT:?}/var/cache/xbps"         # throw away the delivery boxes (parts are unpacked now)

# Check the toolbox has every tool GOLEM2.0's scripts use; stop here if one is missing.
NEED="init getty login sh mount mountpoint hostname reboot umount ip udhcpc killall pgrep sleep cat cut sort tail tr grep basename readlink chmod base64 stty date uname free dmesg"
HAVE=$(chroot "$ROOT" /usr/bin/busybox --list)
MISSING=""
for t in $NEED; do echo "$HAVE" | grep -qx "$t" || MISSING="$MISSING $t"; done
if [ -n "$MISSING" ]; then
    echo "Toolbox is missing:$MISSING"; echo "Toolbox has:"; echo "$HAVE" | tr '\n' ' '; echo; exit 1
fi
echo "Toolbox has every tool we use."
echo "Size with everything: $(du -xsh "$ROOT" | cut -f1)" | tee -a "$OUT/parts-received.txt"

echo "== Step 3b: make it light"
# Firmware: keep only what firmware-keep.txt names, remove the rest.
FW="$ROOT/usr/lib/firmware"
KEEP=$(sed 's/#.*//' firmware-keep.txt | tr -s ' \n' ' ')
find "$FW" \( -type f -o -type l \) | while read -r f; do
    rel=${f#"$FW"/}; keep=no
    for pat in $KEEP; do case "$rel" in $pat) keep=yes;; esac; done
    if [ "$keep" = no ]; then rm -f "$f"; fi
done
find "$FW" -type d -empty -delete
# Intel Wi-Fi: each card comes in many versions (e.g. -29, -34, -36). Keep only the newest.
for f in "$FW"/iwlwifi-*.ucode*; do
    [ -e "$f" ] || continue
    card=${f%-*}                                  # the name without its version number
    newest=$(ls "$card"-*.ucode* | sort -V | tail -n1)
    if [ "$f" != "$newest" ]; then rm -f "$f"; fi
done
# Kernel drivers: remove every folder named in drivers-remove.txt.
for k in "$ROOT"/usr/lib/modules/*/kernel; do
    sed 's/#.*//' drivers-remove.txt | while read -r d; do
        if [ -n "$d" ]; then rm -rf "${k:?}/$d"; fi
    done
    depmod -b "$ROOT" "$(basename "$(dirname "$k")")"   # update the kernel's driver index
done
# Manuals, translations and programmer files: not needed to run anything.
rm -rf "${ROOT:?}"/usr/share/man "${ROOT:?}"/usr/share/doc "${ROOT:?}"/usr/share/info \
       "${ROOT:?}"/usr/share/locale "${ROOT:?}"/usr/include
xbps-reconfigure -r "$ROOT" -fa          # finish setting up every part (remakes the starter pack, now smaller)
echo "Size after making it light: $(du -xsh "$ROOT" | cut -f1)" | tee -a "$OUT/parts-received.txt"
echo "The 25 heaviest folders:" | tee -a "$OUT/parts-received.txt"
du -xm "$ROOT" | sort -n | tail -n 25 | sed "s|$ROOT||" | tee -a "$OUT/parts-received.txt"

echo "== Step 4: add GOLEM2.0's own files"
# Busybox: point the names we use (init, getty, login, sh) at the one tiny toolbox.
mkdir -p "$ROOT/usr/local/bin" "$ROOT/etc/golem"
for name in busybox init getty login sh; do
    ln -sf /usr/bin/busybox "$ROOT/usr/local/bin/$name"
done
cp files/inittab "$ROOT/etc/inittab"
cp files/start   "$ROOT/etc/golem/start"; chmod +x "$ROOT/etc/golem/start"
# The admin permission, the address helper, and your two internet tools.
cp files/doas.conf "$ROOT/etc/doas.conf"; chmod 400 "$ROOT/etc/doas.conf"
cp files/udhcpc.script "$ROOT/etc/golem/udhcpc.script"; chmod +x "$ROOT/etc/golem/udhcpc.script"
cp tools/phone tools/wifi "$ROOT/usr/local/bin/"; chmod +x "$ROOT/usr/local/bin/phone" "$ROOT/usr/local/bin/wifi"
cp files/github.conf "$ROOT/etc/golem/github.conf"
cp tools/report tools/task "$ROOT/usr/local/bin/"; chmod +x "$ROOT/usr/local/bin/report" "$ROOT/usr/local/bin/task"
cp "$OUT/parts-received.txt" "$ROOT/etc/golem/parts-received.txt"   # so reports can include it
# Short names for the kernel and starter pack, so the boot menu never needs changing.
cd "$ROOT/boot"
ln -sf "$(ls vmlinuz-* | head -n1)" vmlinuz
ln -sf "$(ls initramfs-*.img | head -n1)" initramfs.img
cd - >/dev/null

echo "== Step 5: add you"
# You: lilgolemwitch. First password: arise (change it with: passwd).
# The main admin account (root) stays locked for now.
HASH=$(openssl passwd -6 arise)
echo "lilgolemwitch:x:1000:1000:Lil Golem:/home/lilgolemwitch:/usr/local/bin/sh" >> "$ROOT/etc/passwd"
echo "lilgolemwitch:x:1000:" >> "$ROOT/etc/group"
touch "$ROOT/etc/shadow"
sed -i '/^root:/d' "$ROOT/etc/shadow"; echo "root:!:20000:0:99999:7:::" >> "$ROOT/etc/shadow"
echo "lilgolemwitch:$HASH:20000:0:99999:7:::" >> "$ROOT/etc/shadow"
mkdir -p "$ROOT/home/lilgolemwitch"
chown 1000:1000 "$ROOT/home/lilgolemwitch"
umount "$ROOT/proc" "$ROOT/sys" "$ROOT/dev"   # cooking inside the room is finished

echo "== Step 6: make the start room (64 MB): the boot menu"
grub-mkstandalone -O x86_64-efi -o /tmp/BOOTX64.EFI "boot/grub/grub.cfg=files/grub.cfg"
mkfs.vfat -F 32 -s 1 -C -n GOLEMSTART /tmp/start.img 65536
mmd   -i /tmp/start.img ::/EFI ::/EFI/BOOT
mcopy -i /tmp/start.img /tmp/BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI

echo "== Step 7: make the system room, just big enough (what's inside + 15% + 64 MB)"
USED=$(du -xsm "$ROOT" | cut -f1)
SYS=$(( USED * 115 / 100 + 64 ))
mkfs.ext4 -q -m 0 -L GOLEMSYS -d "$ROOT" /tmp/system.img "${SYS}M"

echo "== Step 8: put both rooms into one pendrive file"
truncate -s "$(( 1 + 64 + SYS + 1 ))M" "$OUT/golem2.img"
sfdisk -q "$OUT/golem2.img" <<EOF
label: gpt
start=1MiB, size=64MiB, type=uefi, name=start
start=65MiB, size=${SYS}MiB, type=linux, name=system
EOF
dd if=/tmp/start.img  of="$OUT/golem2.img" bs=1M seek=1  conv=notrunc status=none
dd if=/tmp/system.img of="$OUT/golem2.img" bs=1M seek=65 conv=notrunc status=none
echo "Pendrive file size: $(( 1 + 64 + SYS + 1 )) MB" | tee -a "$OUT/parts-received.txt"

echo "== Step 9: squeeze it for download"
xz -T0 -6 "$OUT/golem2.img"
ls -lh "$OUT"
echo "== Done: golem2.img.xz is ready."
