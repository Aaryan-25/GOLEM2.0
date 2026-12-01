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
xbps-install -y grub-x86_64-efi e2fsprogs dosfstools mtools xz kmod openssl curl gcc make bzip2 tar kernel-libc-headers

echo "== Step 1b: build the toolbox from BusyBox's source code, with only the tools in toolbox.txt"
BB=busybox-1.37.0
curl -sSfL -o /tmp/$BB.tar.bz2 https://busybox.net/downloads/$BB.tar.bz2
# Check the source is exactly the one we expect (its fingerprint); stop if anyone changed it.
echo "3311dff32e746499f4df0d5df04d7eb396382d7e108bb9250e7b519b837043a4  /tmp/$BB.tar.bz2" | sha256sum -c -
tar -xjf /tmp/$BB.tar.bz2 -C /tmp
HERE=$(pwd); cd /tmp/$BB
make -s allnoconfig                                    # start with every tool switched off
for t in $(sed 's/#.*//' "$HERE/toolbox.txt"); do      # switch on each tool on the list
    c=CONFIG_$(echo "$t" | tr 'a-z' 'A-Z')
    sed -i "s/^# $c is not set/$c=y/" .config
done
sed 's/#.*//' "$HERE/toolbox-settings.txt" | while read -r line; do   # and the extra switches
    [ -z "$line" ] && continue
    c=${line%%=*}
    sed -i "/^# $c is not set/d; /^$c=/d" .config; echo "$line" >> .config
done
yes "" | make -s oldconfig >/dev/null                  # fill in anything left with defaults
make -s -j"$(nproc)"
cp busybox /tmp/busybox; cd "$HERE"
echo "The toolbox has: $(/tmp/busybox --list | tr '\n' ' ')"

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
# Why the language data (ICU) arrives: print who asks for it, up to a part on our list.
why() { for p in $(xbps-query -r "$ROOT" -X "$1" 2>/dev/null); do n=$(xbps-uhelper getpkgname "$p")
        echo "$2$n needs $1"; why "$n" "$2  "; done; }
echo "Who pulls in the language data (ICU):" | tee -a "$OUT/parts-received.txt"
why libicu78 "  " | sort -u | tee -a "$OUT/parts-received.txt"
rm -rf "${ROOT:?}/var/cache/xbps"         # throw away the delivery boxes (parts are unpacked now)

# Check the toolbox has every tool GOLEM2.0's scripts use; stop here if one is missing.
NEED=$(sed "s/#.*//" toolbox.txt)
HAVE=$(/tmp/busybox --list)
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
# The language data (ICU, about 32 MB): only sqlite asks for it (util-linux -> liblastlog2 -> sqlite),
# and only for its "upper/lower/LIKE in every language" extras, which nothing in GOLEM2.0 uses.
# The small ICU libraries stay, so every program still starts; only the big data file goes.
rm -rf "${ROOT:?}"/usr/share/icu
echo "Programs that can use sqlite (and so ICU):" | tee -a "$OUT/parts-received.txt"
grep -rl "libsqlite3.so" "$ROOT"/usr/bin "$ROOT"/usr/lib/security 2>/dev/null | sed "s|$ROOT|  |" | tee -a "$OUT/parts-received.txt"
# Manuals, translations and programmer files: not needed to run anything.
rm -rf "${ROOT:?}"/usr/share/man "${ROOT:?}"/usr/share/doc "${ROOT:?}"/usr/share/info \
       "${ROOT:?}"/usr/share/locale "${ROOT:?}"/usr/include
xbps-reconfigure -r "$ROOT" -fa          # finish setting up every part (remakes the starter pack, now smaller)
# The starter pack is made now, so its maker (dracut) is no longer needed on GOLEM2.0: take it off,
# with the helpers only it uses. (The kernel part lists dracut as needed; -F tells the shop to allow it.)
# A helper is taken off only if nothing else on the system needs it; otherwise it stays and we say why.
BEFORE=$(du -xsm "$ROOT" | cut -f1)
OFF=""
for p in dracut cpio kpartx device-mapper libaio; do
    others=$(for r in $(xbps-query -r "$ROOT" -X "$p" 2>/dev/null); do xbps-uhelper getpkgname "$r"; done \
             | grep -vxE 'dracut|cpio|kpartx|device-mapper|libaio|linux-base' | tr '\n' ' ')
    if [ -z "$others" ]; then OFF="$OFF $p"; else echo "Keeping $p: also needed by $others"; fi
done
xbps-remove -r "$ROOT" -Fy $OFF >/dev/null
rm -rf "${ROOT:?}"/etc/dracut.conf.d "${ROOT:?}"/usr/lib/dracut
echo "Starter-pack maker taken off:$OFF ($BEFORE -> $(du -xsm "$ROOT" | cut -f1) MB)" | tee -a "$OUT/parts-received.txt"
echo "Size after making it light: $(du -xsh "$ROOT" | cut -f1)" | tee -a "$OUT/parts-received.txt"
echo "The 25 heaviest folders:" | tee -a "$OUT/parts-received.txt"
du -xm "$ROOT" | sort -n | tail -n 25 | sed "s|$ROOT||" | tee -a "$OUT/parts-received.txt"

echo "== Step 3c: build the graphics and the Control Panel (graphics.sh)"
mkdir -p "$ROOT/usr/local/bin"
sh graphics.sh "$ROOT"

echo "== Step 4: add GOLEM2.0's own files"
# The toolbox: put it in, and give its main tools their names (init, getty, login, sh, passwd, reboot, poweroff).
mkdir -p "$ROOT/usr/local/bin" "$ROOT/etc/golem" "$ROOT/mnt"
cp /tmp/busybox "$ROOT/usr/local/bin/busybox"
for name in init getty login sh passwd reboot poweroff; do
    ln -sf busybox "$ROOT/usr/local/bin/$name"
done
cp files/inittab "$ROOT/etc/inittab"
cp files/issue   "$ROOT/etc/issue"           # the words above the login screen
cp files/start   "$ROOT/etc/golem/start"; chmod +x "$ROOT/etc/golem/start"
cp files/serial-login "$ROOT/etc/golem/serial-login"; chmod +x "$ROOT/etc/golem/serial-login"
# The admin permission, the address helper, and your two internet tools.
cp files/doas.conf "$ROOT/etc/doas.conf"; chmod 400 "$ROOT/etc/doas.conf"
cp files/udhcpc.script "$ROOT/etc/golem/udhcpc.script"; chmod +x "$ROOT/etc/golem/udhcpc.script"
cp tools/phone tools/wifi "$ROOT/usr/local/bin/"; chmod +x "$ROOT/usr/local/bin/phone" "$ROOT/usr/local/bin/wifi"
cp files/github.conf "$ROOT/etc/golem/github.conf"
cp tools/report tools/task "$ROOT/usr/local/bin/"; chmod +x "$ROOT/usr/local/bin/report" "$ROOT/usr/local/bin/task"
cp "$OUT/parts-received.txt" "$ROOT/etc/golem/parts-received.txt"   # so reports can include it
cp tools/update "$ROOT/usr/local/bin/"; chmod +x "$ROOT/usr/local/bin/update"
echo "v${GOLEM_VERSION:-0}" > "$ROOT/etc/golem/version"   # which version this is (update compares it)
echo "v${GOLEM_VERSION:-0}" > "$OUT/version.txt"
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

echo "-- Check the password 'arise' against the stored one:"
SALT=$(grep '^lilgolemwitch:' "$ROOT/etc/shadow" | cut -d: -f2 | cut -d'$' -f3)
[ "$(openssl passwd -6 -salt "$SALT" arise)" = "$(grep '^lilgolemwitch:' "$ROOT/etc/shadow" | cut -d: -f2)" ] && echo "password matches" || echo "PASSWORD DOES NOT MATCH"

echo "== Step 6: make the start room (64 MB): the boot menu"
grub-mkstandalone -O x86_64-efi -o /tmp/BOOTX64.EFI "boot/grub/grub.cfg=files/grub.cfg"
mkfs.vfat -F 32 -s 1 -C -n GOLEMSTART /tmp/start.img 65536
mmd   -i /tmp/start.img ::/EFI ::/EFI/BOOT
mcopy -i /tmp/start.img /tmp/BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI
# The letterbox (32 GB): a normal room Windows can open. Holds the boot diary, takes your token file,
# and (soon) carries the Golem Key app. Made empty here, so it packs to almost nothing in the download.
mkfs.vfat -F 32 -C -n GOLEMBOX /tmp/box.img 33554432
printf 'This is GOLEM2.0s letterbox.\r\n- GOLEM-DIARY.TXT: what GOLEM2.0 found on its last start.\r\n- To give GOLEM2.0 your GitHub token: save it here as github-token.txt.\r\n  On the next start it is moved somewhere safe and deleted from here.\r\n' > /tmp/readme.txt
mcopy -i /tmp/box.img /tmp/readme.txt ::/README.TXT

echo "== Step 7: make the system room (1 GB, room to grow)"
USED=$(du -xsm "$ROOT" | cut -f1); echo "Inside: ${USED} MB of 1024 MB"
[ "$USED" -lt 900 ] || { echo "Too big for a 1 GB room!"; exit 1; }
# (Two newer ext4 features are switched off, because the boot menu can't read them.)
mkfs.ext4 -q -m 0 -O ^metadata_csum_seed,^orphan_file -L GOLEMSYS -d "$ROOT" /tmp/system.img 1024M
cp /tmp/system.img "$OUT/system.img"       # also kept alone: this is what "update" downloads

echo "== Step 8: the pendrive file: start room + system room A + empty room B + letterbox"
# (Your data room is made on the pendrive itself, on the first start.)
truncate -s 34883M "$OUT/golem2.img"           # 2113 MB of rooms + 32 GB letterbox + 2 MB for the table's backup
sfdisk -q "$OUT/golem2.img" <<EOF
label: gpt
start=1MiB,    size=64MiB,   type=uefi,  name=golem-start
start=65MiB,   size=1024MiB, type=linux, name=golem-a
start=1089MiB, size=1024MiB, type=linux, name=golem-b
start=2113MiB, size=32768MiB, type=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7, name=golem-box
EOF
dd if=/tmp/start.img  of="$OUT/golem2.img" bs=1M seek=1  conv=notrunc status=none
dd if=/tmp/system.img of="$OUT/golem2.img" bs=1M seek=65 conv=notrunc status=none
dd if=/tmp/box.img    of="$OUT/golem2.img" bs=1M seek=2113 conv=notrunc,sparse status=none

echo "== Step 9: squeeze it for download"
xz -T0 -6 "$OUT/golem2.img"
xz -T0 -6 "$OUT/system.img"
(cd "$OUT" && sha256sum system.img.xz > system.img.sha256)
ls -lh "$OUT"
echo "== Done: golem2.img.xz is ready."
