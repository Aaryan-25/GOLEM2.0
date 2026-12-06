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
xbps-install -y grub-x86_64-efi e2fsprogs dosfstools mtools xz kmod openssl curl gcc make bzip2 tar kernel-libc-headers zstd gnupg gawk cpio ncurses-devel

echo "== Step 1b: build the toolbox from BusyBox's source code, with only the tools in toolbox.txt"
BB=busybox-1.37.0
if [ -s /downloads/$BB.tar.bz2 ]; then cp /downloads/$BB.tar.bz2 /tmp/   # (kept between cooks, see cook.yml)
else curl -sSfL --retry 3 -o /tmp/$BB.tar.bz2 https://busybox.net/downloads/$BB.tar.bz2; fi
# Check the source is exactly the one we expect (its fingerprint); stop if anyone changed it.
echo "3311dff32e746499f4df0d5df04d7eb396382d7e108bb9250e7b519b837043a4  /tmp/$BB.tar.bz2" | sha256sum -c -
tar -xjf /tmp/$BB.tar.bz2 -C /tmp
HERE=$(pwd); cd /tmp/$BB
# The map's script gap (the Council, 4 Dec): sh and awk ask the Mask before running a script file they're
# given by name, and sh before reading a file with "." (mask/ask-mask.h; 0x78 = x, a script; 0x73 = s, read
# with "."). A login's start file the Mask refuses is skipped with a message (so you can't be locked out).
sh "$HERE/mask/patch-runner.sh" shell/ash.c '\tsetinputfd(fd, flags & INPUT_PUSH_FILE);' \
    '\tif (golem_mask_says_no(fd, (flags & INPUT_PUSH_FILE) ? 0x73 : 0x78)) { close(fd); if (flags & INPUT_NOFILE_OK) { ash_msg("the Mask skipped %s: not on the map", fname); fd = -1; goto out; } exitstatus = 126; ash_msg_and_raise_error("the Mask stopped %s: not on the map (it asks you its room)", fname); }' "$HERE" || exit 1
sh "$HERE/mask/patch-runner.sh" editors/awk.c 'fd = xopen_stdin(g_progname);' \
    'if (golem_mask_says_no(fd, 0x78)) bb_error_msg_and_die("the Mask stopped %s: not on the map (it asks you its room)", g_progname);' "$HERE" || exit 1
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
cp busybox /tmp/busybox
# The same toolbox, but needing nothing else (static): for the cages' tiny Linux.
sed -i 's/^# CONFIG_STATIC is not set/CONFIG_STATIC=y/' .config; make -s -j"$(nproc)" >/dev/null 2>&1 && cp busybox /tmp/busybox-static
cd "$HERE"
echo "The toolbox has: $(/tmp/busybox --list | tr '\n' ' ')"

echo "== Step 1c: the Golem Key app's engine (QEMU for Windows, from MSYS2; fingerprints checked)"
# It goes into the letterbox, not the system room (see key/engine.sh).
mkdir -p /tmp/key/golem-key
sh key/engine.sh /tmp/key/golem-key/engine "$OUT/engine-received.txt"
cp key/key.ps1 /tmp/key/golem-key/
sed 's/$/\r/' key/GOLEM-KEY.cmd > /tmp/key/GOLEM-KEY.cmd       # Windows line endings

echo "== Step 2: prepare the system room"
# Trust the shop's signature (so parts can't be swapped by someone else).
mkdir -p "$ROOT/var/db/xbps/keys" "$ROOT/etc/dracut.conf.d" "$ROOT/proc" "$ROOT/sys" "$ROOT/dev"
cp /var/db/xbps/keys/* "$ROOT/var/db/xbps/keys/"
cp files/dracut.conf "$ROOT/etc/dracut.conf.d/golem.conf"
# Let the parts' own setup steps see the hardware info they need while cooking.
mount --bind /proc "$ROOT/proc"; mount --bind /sys "$ROOT/sys"; mount --bind /dev "$ROOT/dev"

echo "== Step 3: get ONLY the parts on parts.txt"
# Void's nftables asks for Python (only for its Python add-on, which GOLEM2.0 doesn't use): never bring it.
mkdir -p "$ROOT/etc/xbps.d"; echo "ignorepkg=python3" > "$ROOT/etc/xbps.d/golem-no-python.conf"
PARTS=$(sed 's/#.*//' parts.txt | tr -s ' \n' ' ')
XBPS_ARCH=x86_64 xbps-install -Sy -r "$ROOT" -R "$SHOP" $PARTS
xbps-query -r "$ROOT" -l > "$OUT/parts-received.txt"   # write down everything that arrived
[ -e "$ROOT/usr/bin/python3" ] && { echo "Python arrived; GOLEM2.0 carries no Python"; exit 1; }
chroot "$ROOT" /usr/bin/nft --version || { echo "The firewall (nft) doesn't run"; exit 1; }
KV=$(ls "$ROOT/usr/lib/modules" | head -n1)
{ ls "$ROOT/usr/lib/modules/$KV/kernel/drivers/net/tun.ko"* || grep -q 'kernel/drivers/net/tun.ko' "$ROOT/usr/lib/modules/$KV/modules.builtin"; } \
    || { echo "The VPN's tunnel driver (tun) is missing"; exit 1; }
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
# ...and every "$bb TOOL" our own scripts use must be on the toolbox list (else it fails only on the laptop).
USED=$(grep -ho '\$bb [a-z0-9_.-]*' files/start files/udhcpc.script tools/* panel/pages panel/start-pages panel/golem-watch | cut -d' ' -f2 | sort -u)
for t in $USED; do echo "$HAVE" | grep -qx "$t" || MISSING="$MISSING $t"; done
if [ -n "$MISSING" ]; then echo "Our scripts use tools the toolbox lacks:$MISSING"; exit 1; fi
echo "Toolbox has every tool we use."
echo "Size with everything: $(du -xsh "$ROOT" | cut -f1)" | tee -a "$OUT/parts-received.txt"

echo "== Step 3b: make it light"
# Firmware: keep only what firmware-keep.txt and the laptop cards (laptops/*.txt) name, remove the rest.
FW="$ROOT/usr/lib/firmware"
KEEP=$( { sed 's/#.*//' firmware-keep.txt; sed -n 's/#.*//; s/^firmware://p' laptops/*.txt; } | tr -s ' \n' ' ')
find "$FW" \( -type f -o -type l \) | while read -r f; do
    rel=${f#"$FW"/}; keep=no
    for pat in $KEEP; do case "$rel" in $pat|$pat.zst|$pat.xz) keep=yes;; esac; done      # (firmware may be packed)
    if [ "$keep" = no ]; then rm -f "$f"; fi
done
find "$FW" -type d -empty -delete
# Intel Wi-Fi: each card comes in many versions (e.g. -29, -34, -36). Keep only the newest
# (in both places: the top folder and intel/iwlwifi), then drop shortcuts that point nowhere.
for f in "$FW"/iwlwifi-*.ucode* "$FW"/intel/iwlwifi/iwlwifi-*.ucode*; do
    [ -e "$f" ] || [ -L "$f" ] || continue
    card=${f%-*}                                  # the name without its version number
    newest=$(ls "$card"-*.ucode* | sort -V | tail -n1)
    if [ "$f" != "$newest" ]; then rm -f "$f"; fi
done
find "$FW" -xtype l -delete
# Kernel drivers: remove every folder named in drivers-remove.txt.
for k in "$ROOT"/usr/lib/modules/*/kernel; do
    sed 's/#.*//' drivers-remove.txt | while read -r d keepword keep; do
        [ -n "$d" ] || continue
        if [ "$keepword" = "keep:" ]; then          # everything in it except the named sub-folders
            for sub in "${k:?}/$d"/*; do
                hit=no; for kp in $keep; do case "${sub##*/}" in $kp) hit=yes ;; esac; done
                [ $hit = yes ] || rm -rf "$sub"
            done
        else rm -rf "${k:?}/$d"; fi
    done
    depmod -b "$ROOT" "$(basename "$(dirname "$k")")"   # update the kernel's driver index
done
# Every laptop card's drivers and firmware must still be here: the first flash must just work.
echo "Laptop cards (every driver and firmware they name is here):" | tee -a "$OUT/parts-received.txt"
LOST=""
for card in laptops/*.txt; do
    for m in $(sed -n 's/#.*//; s/^driver://p' "$card"); do
        re=$(echo "$m" | sed 's/[-_]/[-_]/g')        # (driver files spell - and _ either way)
        find "$ROOT"/usr/lib/modules/*/kernel -regextype posix-extended -regex ".*/$re\.ko(\..*)?" | grep -q . || \
            grep -Eq "/$re\.ko\$" "$ROOT"/usr/lib/modules/*/modules.builtin || LOST="$LOST $card:driver:$m"
    done
    for pat in $(sed -n 's/#.*//; s/^firmware://p' "$card"); do
        found=no; for f in "$FW"/$pat "$FW"/$pat.zst "$FW"/$pat.xz; do [ -e "$f" ] && found=yes && break; done
        [ $found = yes ] || LOST="$LOST $card:firmware:$pat"
    done
    echo "  $(sed -n 's/^name: //p' "$card")" | tee -a "$OUT/parts-received.txt"
done
[ -z "$LOST" ] || { echo "MISSING for a laptop:$LOST"; exit 1; }
# ...and every one of them must really LOAD: each driver and everything it needs is here, with every
# symbol it uses (i915 once needed CEC from a removed folder: no screen on the real Dell, 5 Dec).
for kv in "$ROOT"/usr/lib/modules/*; do
    kv=${kv##*/}
    # The kernel's own symbol list comes with its headers (Module.symvers), installed in the kitchen only.
    kmaj=$(echo "$kv" | cut -d. -f1-2); xbps-install -y "linux$kmaj-headers" >/dev/null 2>&1
    sv=$(ls /usr/src/kernel-headers-"$kv"/Module.symvers 2>/dev/null | head -n 1)
    [ -n "$sv" ] || { echo "The kernel's symbol list (Module.symvers for $kv) is missing: can't check that the drivers load"; ls /usr/src; exit 1; }
    depmod -b "$ROOT" -e -E "$sv" "$kv" 2> /tmp/depmod-e.txt
    echo "Drivers checked against the kernel's symbols: $(grep -c 'needs unknown symbol' /tmp/depmod-e.txt) unknown symbol(s) in all drivers" | tee -a "$OUT/parts-received.txt"
    for card in laptops/*.txt; do
        for m in $(sed -n 's/#.*//; s/^driver://p' "$card"); do
            chain=$(modprobe -d "$ROOT" -S "$kv" --show-depends "$m" 2>&1) || { LOST="$LOST $card:$m:$chain"; continue; }
            for f in $(echo "$chain" | sed -n 's/^insmod \([^ ]*\).*/\1/p'); do
                n=$(basename "$f" | sed 's/\.ko.*//')
                grep -q "/$n\.ko.* needs unknown symbol" /tmp/depmod-e.txt && LOST="$LOST $card:$m(needs $n, which can't load)"
            done
        done
    done
done
[ -z "$LOST" ] || { echo "A laptop's driver can't load:$LOST"; grep "needs unknown symbol" /tmp/depmod-e.txt | head -n 20; exit 1; }
mkdir -p "$ROOT/usr/local/lib/golem/laptops"; cp laptops/*.txt "$ROOT/usr/local/lib/golem/laptops/"
# The language data (ICU, about 32 MB): only sqlite asks for it (util-linux -> liblastlog2 -> sqlite),
# and only for its "upper/lower/LIKE in every language" extras, which nothing in GOLEM2.0 uses.
# The small ICU libraries stay, so every program still starts; only the big data file goes.
rm -rf "${ROOT:?}"/usr/share/icu
echo "Programs that can use sqlite (and so ICU):" | tee -a "$OUT/parts-received.txt"
grep -rl "libsqlite3.so" "$ROOT"/usr/bin "$ROOT"/usr/lib/security 2>/dev/null | sed "s|$ROOT|  |" | tee -a "$OUT/parts-received.txt"
# Manuals, translations and programmer files: not needed to run anything.
rm -rf "${ROOT:?}"/usr/share/man "${ROOT:?}"/usr/share/doc "${ROOT:?}"/usr/share/info \
       "${ROOT:?}"/usr/share/locale "${ROOT:?}"/usr/include
mkdir -p "$ROOT/usr/lib/dracut/modules.d/90golem-unlock"           # the unlock step (asks your password)
cp unlock/module-setup.sh unlock/golem-unlock.sh "$ROOT/usr/lib/dracut/modules.d/90golem-unlock/"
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
# Four small cuts (Keeper, 2 Dec 2026). Each prints its before -> after size in MB.
mb() { du -xsm "$@" 2>/dev/null | tail -n1 | cut -f1; }
# 1. Sound settings (ALSA): kept now, sound is on (proper build, 2 Dec); they tell the sound drivers
#    how each laptop's speakers, headphones and mics are wired.
echo "Sound settings: $(mb "$ROOT/usr/share/alsa") MB (kept: sound is on)" | tee -a "$OUT/parts-received.txt"
# 2. Text converters (gconv): keep only the common ones (UTF-16/32/7, Western European); plain text (UTF-8)
#    is built into the C library. The converter index (.cache) goes too, so the C library reads the plain
#    list and simply says "can't convert" for a removed one, instead of failing to find it.
G="$ROOT/usr/lib/gconv"; B=$(mb "$G")
for f in "$G"/*.so; do case "${f##*/}" in UTF-16.so|UTF-32.so|UTF-7.so|ISO8859-1.so|ISO8859-15.so|CP1252.so) ;; *) rm -f "$f" ;; esac; done
rm -f "$G/gconv-modules.cache"
echo "Text converters: $B -> $(mb "$G") MB" | tee -a "$OUT/parts-received.txt"
# 3. Hardware name list (hwdb): drop the parts not useful here (network-card maker names by MAC, ACPI and
#    Bluetooth maker names, SDIO/Hyper-V lists), remake the list, then drop its sources (only needed to remake it).
#    Kept: PCI and USB names (the part list uses them), keyboard, touchpad and sensor fixes.
HW="$ROOT/usr/lib/udev/hwdb.d"; B=$(( $(mb "$HW") + $(mb "$ROOT/etc/udev") ))
rm -f "$HW"/20-OUI.hwdb "$HW"/20-acpi-vendor.hwdb "$HW"/20-bluetooth-vendor-product.hwdb "$HW"/20-sdio-*.hwdb "$HW"/20-vmbus-class.hwdb
chroot "$ROOT" /usr/bin/udevadm hwdb --update
echo "Hardware name list kept from: $(ls "$HW" | tr '\n' ' ')" | tee -a "$OUT/parts-received.txt"
rm -rf "${HW:?}"
echo "Hardware name list: $B -> $(mb "$ROOT/etc/udev") MB" | tee -a "$OUT/parts-received.txt"
# 4. The parts shop's own records (/var/db/xbps): GOLEM2.0 has no parts shop (it updates as a whole room),
#    so these are never read. The same list is kept outside, in parts-received.txt.
echo "Parts-shop records: $(mb "$ROOT/var/db/xbps") MB, removed" | tee -a "$OUT/parts-received.txt"
# (Before they go: which Void part brought each file, for the map. Kitchen only.)
for p in $(xbps-query -r "$ROOT" -l | awk '{print $2}'); do n=$(xbps-uhelper getpkgname "$p")
    xbps-query -r "$ROOT" -f "$n" | sed "s| -> .*||; s|$|\t$n|"; done > /tmp/owners.txt
rm -rf "${ROOT:?}"/var/db/xbps "${ROOT:?}"/var/cache/xbps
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
# A few everyday commands for the terminal, when the system has none of its own (task 3 on the Dell, 5 Dec).
for name in awk free uptime; do [ -e "$ROOT/usr/bin/$name" ] || ln -sf busybox "$ROOT/usr/local/bin/$name"; done
# bash (GADA's terminal shell) built from GNU's source, the same version as Void's (5.3), only so it asks the
# Mask before running a script file it's given ("bash file"), like the toolbox's sh (the Council, 4 Dec).
BASH_V=bash-5.3; BASH_SUM=0d5cd86965f869a26cf64f4b71be7b96f90a3ba8b3d74e27e8e9d9d5550f31ba
curl -sSfL --retry 3 -o /tmp/$BASH_V.tar.gz https://mirrors.kernel.org/gnu/bash/$BASH_V.tar.gz
got=$(sha256sum /tmp/$BASH_V.tar.gz | cut -d' ' -f1)
if [ "$BASH_SUM" = PIN_ME ]; then echo "NOT PINNED YET: $BASH_V.tar.gz has fingerprint $got (put it in build.sh)"
else echo "$BASH_SUM  /tmp/$BASH_V.tar.gz" | sha256sum -c - || exit 1; fi
tar -xzf /tmp/$BASH_V.tar.gz -C /tmp
(cd /tmp/$BASH_V && sh "$HERE/mask/patch-runner.sh" shell.c 'if ((fd < 0) && (errno == ENOENT) && (absolute_program (filename) == 0))' \
        '  if (golem_mask_says_no (fd, 0x78)) { internal_error ("%s: the Mask stopped it: not on the map (it asks you its room)", filename); exit (126); }' "$HERE" \
    && sh "$HERE/mask/patch-runner.sh" builtins/evalfile.c 'if (fd < 0 || (fstat (fd, &finfo) == -1))' \
        '  if (fd >= 0 && golem_mask_says_no (fd, 0x73)) { close (fd); fd = -1; errno = EPERM; }' "$HERE" \
    && ./configure -q --prefix=/usr --without-bash-malloc --disable-nls --with-curses >/tmp/bash-build.log 2>&1 && make -s -j"$(nproc)" >>/tmp/bash-build.log 2>&1 \
    && strip bash && cp bash "$ROOT/usr/bin/bash") || { tail -n 30 /tmp/bash-build.log; echo "bash with the Mask's check didn't build"; exit 1; }
echo "bash: built with the Mask's check ($($ROOT/usr/bin/bash --version | head -n 1))"
# dnsmasq (the Lantern's lookup helper) built from its source, the same version as Void's (2.93, the same
# fingerprint Void checks), with nftset added: Void's has none, and "no lookup, no connection" needs the
# helper to put every address it looked up into the firewall's looked-up list (the Auditor's later item).
DM_V=dnsmasq-2.93; DM_SUM=cc967771abdafeb43d10db18932d6b59fd4bed2c69c22acf8cb96aff6920d55f
curl -sSfL --retry 3 -o /tmp/$DM_V.tar.gz https://www.thekelleys.org.uk/dnsmasq/$DM_V.tar.gz
echo "$DM_SUM  /tmp/$DM_V.tar.gz" | sha256sum -c - || exit 1
xbps-install -y libnftables-devel libmnl-devel pkgconf >/dev/null
tar -xzf /tmp/$DM_V.tar.gz -C /tmp
(cd /tmp/$DM_V && make -s COPTS="-DHAVE_NFTSET" >/tmp/dnsmasq-build.log 2>&1 && strip src/dnsmasq && cp src/dnsmasq "$ROOT/usr/sbin/dnsmasq") \
    || { tail -n 30 /tmp/dnsmasq-build.log; echo "dnsmasq with nftset didn't build"; exit 1; }
"$ROOT/usr/sbin/dnsmasq" --version | grep -q ' nftset' || { echo "dnsmasq was built without nftset"; exit 1; }
echo "dnsmasq: built with nftset ($("$ROOT/usr/sbin/dnsmasq" --version | head -n 1))"
mkdir -p "$ROOT/etc/modprobe.d"; echo "blacklist nouveau   # (GOLEM2.0's start loads it only when no other driver has the screen)" > "$ROOT/etc/modprobe.d/golem-nouveau.conf"
cp files/inittab "$ROOT/etc/inittab"
cp files/issue   "$ROOT/etc/issue"           # the words above the login screen
cp files/start   "$ROOT/etc/golem/start"; chmod +x "$ROOT/etc/golem/start"
cp files/grubenv.sh "$ROOT/etc/golem/grubenv.sh"; chmod 755 "$ROOT/etc/golem/grubenv.sh"     # (the boot menu's note; runnable, so it is on the built-in map)
cp files/serial-login "$ROOT/etc/golem/serial-login"; chmod +x "$ROOT/etc/golem/serial-login"
# The admin permission, the address helper, and your two internet tools.
cp files/doas.conf "$ROOT/etc/doas.conf"; chmod 400 "$ROOT/etc/doas.conf"
mkdir -p "$ROOT/etc/golem"; cp files/gada-run.txt "$ROOT/etc/golem/gada-run.txt"   # GADA's F5, per kind of file
cp files/gada-shellrc files/gada-errors.txt files/gada-explain.txt files/bt-dbus.conf "$ROOT/etc/golem/"   # GADA's terminal (marks, prompt pieces, graveyard; error words; plain-words explanations)
cp files/udhcpc.script "$ROOT/etc/golem/udhcpc.script"; chmod +x "$ROOT/etc/golem/udhcpc.script"
cp tools/phone tools/wifi "$ROOT/usr/local/bin/"; chmod +x "$ROOT/usr/local/bin/phone" "$ROOT/usr/local/bin/wifi"
cp files/github.conf "$ROOT/etc/golem/github.conf"
cp tools/report tools/task "$ROOT/usr/local/bin/"; chmod +x "$ROOT/usr/local/bin/report" "$ROOT/usr/local/bin/task"
cp "$OUT/parts-received.txt" "$ROOT/etc/golem/parts-received.txt"   # so reports can include it
cp tools/update tools/save tools/laptop tools/golem-install tools/start tools/golem-passwd tools/golem-roomheader tools/bt tools/guide tools/practice tools/box "$ROOT/usr/local/bin/"
cp tools/golem-autologin tools/save-pendrive tools/golem-print tools/golem-look "$ROOT/usr/local/bin/"
for t in update save laptop golem-install start golem-passwd golem-roomheader bt guide practice box golem-autologin save-pendrive golem-print golem-look; do chmod +x "$ROOT/usr/local/bin/$t"; done
mkdir -p "$ROOT/etc/profile.d"; cp files/profile-start.sh "$ROOT/etc/profile.d/golem-start.sh"   # the Start panel after login
# The Lantern (PLAN item 3): the firewall, the lookup helper and its blocklist, new USB devices waiting.
cp tools/lantern tools/ask tools/friend tools/asus tools/mask tools/room "$ROOT/usr/local/bin/"
for t in lantern ask friend asus mask room; do chmod +x "$ROOT/usr/local/bin/$t"; done
gcc -O2 -Wall -o "$ROOT/usr/local/bin/mask-watch" mask/watch.c -lm
gcc -O2 -Wall -o "$ROOT/usr/local/bin/mask-law" mask/law.c          # the map is the law
gcc -O2 -Wall -o "$ROOT/usr/local/bin/golem-guard" speed/guard.c      # never hang: memory guard, compressed memory, shares, limits, rescue
gcc -O2 -Wall -o "$ROOT/usr/local/bin/echo-feed" echo/feed.c        # Echo's feeding from chats        # the Mask's eyes while running
# The Mask's cages: our own small QEMU, and the tiny Linux that runs inside a cage.
cp tools/cage "$ROOT/usr/local/bin/cage"; chmod +x "$ROOT/usr/local/bin/cage"
sh cage/build-qemu.sh "$ROOT" > /tmp/qemu.txt || { cat /tmp/qemu.txt; echo "The cages' engine didn't build"; exit 1; }
sh cage/build-cage.sh "$ROOT" /tmp/busybox-static > /tmp/cage.txt || { cat /tmp/cage.txt; echo "The cage's tiny Linux didn't build"; exit 1; }
cat /tmp/qemu.txt /tmp/cage.txt | tee -a "$OUT/parts-received.txt"
# Echo (item 5): its engine is a separate download (echo-pack.tar.xz next to the pendrive file); the
# system only carries the command and the pack's fingerprint.
cp tools/echoes "$ROOT/usr/local/bin/echoes"; chmod +x "$ROOT/usr/local/bin/echoes"
cp tools/gada-get "$ROOT/usr/local/bin/gada-get"; chmod +x "$ROOT/usr/local/bin/gada-get"
# The Lab (Echo's Brains page): the command, its trainers (they run only inside the Lab's room on the Asus,
# with the Lab's own Python, a separate download: the base has no Python to run them) and the pinned list.
cp tools/lab "$ROOT/usr/local/bin/lab"; chmod +x "$ROOT/usr/local/bin/lab"
# Every tool goes on the system (so none can be forgotten), and the extensions' guide and examples.
for t in tools/*; do cp "$t" "$ROOT/usr/local/bin/"; chmod 755 "$ROOT/usr/local/bin/${t##*/}"; done
cp extensions/guide.md "$ROOT/usr/local/share/golem/extensions-guide.md"
# Settings (every number, its start and safe range), Info for every page and part (key I), Echo's
# starting recipe and pictures, GADA's terminal lists.
cp settings/settings.txt "$ROOT/usr/local/share/golem/settings.txt"
sh info/make-info.sh "$ROOT/usr/local/share/golem/info" | tee -a "$OUT/parts-received.txt"
cp echo/recipe.txt "$ROOT/usr/local/share/golem/echo-recipe.txt"
mkdir -p "$ROOT/usr/local/share/golem/avatar"; gcc -O2 -o /tmp/avatar echo/avatar.c -I/tmp/stb -lm && /tmp/avatar "$ROOT/usr/local/share/golem/avatar"
mkdir -p "$ROOT/usr/local/share/golem/extension-examples"; for e in extensions/*/; do cp -r "$e" "$ROOT/usr/local/share/golem/extension-examples/"; done
mkdir -p "$ROOT/usr/local/lib/golem/lab"; cp lab/tiny.py lab/lora.py lab/teach.py lab/mix.py lab/merge.py lab/fit.py lab/lock.txt "$ROOT/usr/local/lib/golem/lab/"
[ ! -e "$ROOT/usr/bin/python3" ] || { echo "Python arrived in the base system"; exit 1; }
sh echo/build-echo.sh "$OUT" > /tmp/echo.txt || { cat /tmp/echo.txt; echo "Echo's engine didn't build"; exit 1; }
cat /tmp/echo.txt | tee -a "$OUT/parts-received.txt"; cp "$OUT/echo-pack.sha256" "$ROOT/usr/local/lib/golem/echo-pack.sha256"
# GADA's helpers (Git, clangd, gdb): a separate download too, fetched on first use after my yes (gada-get).
sh gada/build-gada-pack.sh "$OUT" "$SHOP" "$ROOT" > /tmp/gada.txt || { cat /tmp/gada.txt; echo "GADA's helpers didn't build"; exit 1; }
cat /tmp/gada.txt | tee -a "$OUT/parts-received.txt"; cp "$OUT/gada-pack.sha256" "$ROOT/usr/local/lib/golem/gada-pack.sha256"
for b in setpriv unshare mount umount id env comm head find; do      # (the Mask's rooms and checks use these)
    [ -x "$ROOT/usr/bin/$b" ] || { echo "Missing on the system: /usr/bin/$b"; exit 1; }; done
mkdir -p "$ROOT/etc/golem/lantern"; cp files/lantern-dnsmasq.conf "$ROOT/etc/golem/lantern/dnsmasq.conf"
cp files/lantern-usb.rules "$ROOT/usr/lib/udev/rules.d/90-golem-lantern-usb.rules"
# Bluetooth's meeting place (D-Bus) needs a machine name: one made here (it never leaves the laptop).
mkdir -p "$ROOT/var/lib/dbus" && head -c 16 /dev/urandom | od -An -tx1 | tr -d ' \n' > "$ROOT/var/lib/dbus/machine-id"
echo "nameserver 127.0.0.1" > "$ROOT/etc/resolv.conf"        # every lookup asks the Lantern
# The lookup helper runs as its own user (no login), so the firewall can tell its lookups apart.
u=953; while cut -d: -f3 "$ROOT/etc/passwd" | grep -qx $u || cut -d: -f3 "$ROOT/etc/group" | grep -qx $u; do u=$((u-1)); done
grep -q '^dnsmasq:' "$ROOT/etc/group" || echo "dnsmasq:x:$u:" >> "$ROOT/etc/group"
if ! grep -q '^dnsmasq:' "$ROOT/etc/passwd"; then
    echo "dnsmasq:x:$u:$(grep '^dnsmasq:' "$ROOT/etc/group" | cut -d: -f3):the Lantern's lookup helper:/var/empty:/bin/false" >> "$ROOT/etc/passwd"
    [ -f "$ROOT/etc/shadow" ] && echo "dnsmasq:!:1::::::" >> "$ROOT/etc/shadow"
fi
# The blocklist: StevenBlack's hosts list (MIT licence), pinned to one version, fingerprint-checked.
SB=530c7dc68775478f7260c20dd943018a35c65595
curl -sSfL -o /tmp/blocklist "https://raw.githubusercontent.com/StevenBlack/hosts/$SB/hosts"
echo "e81e4f7c7bdbca3038eddefb35e32059929a8386be0a317f9f5d86a5bf68e35a  /tmp/blocklist" | sha256sum -c -
mkdir -p "$ROOT/usr/local/lib/golem"; grep '^0\.0\.0\.0 ' /tmp/blocklist | grep -v ' 0\.0\.0\.0$' | gzip -9 > "$ROOT/usr/local/lib/golem/blocklist.gz"
echo "Blocklist: $(zcat "$ROOT/usr/local/lib/golem/blocklist.gz" | wc -l) sites ($SB)" | tee -a "$OUT/parts-received.txt"
# Who each address belongs to (company and country), for live connections and records, without asking
# anyone: sapics/ip-location-db's "user-country" and "origin-asn" lists (public domain, PDDL), pinned
# to one version, fingerprint-checked, turned into one small file by lantern/where.c.
IPDB=243a5bb7f880fb32ca77fbc736aafae0706fb5ab
mkdir -p /tmp/ipdb
while read -r sum f; do
    curl -sSfL --retry 3 -o "/tmp/ipdb/${f##*/}" "https://raw.githubusercontent.com/sapics/ip-location-db/$IPDB/$f"
    echo "$sum  /tmp/ipdb/${f##*/}" | sha256sum -c -
done <<'EOF'
9b65fac645d3b55ec3321ecbcf42daf93644ddd4c8291ddafe882360028a2165 user-country/user-country-ipv4.csv
5b060632501c8a1c6134ee6b3b5edb4c791078fd7a54673fe9672812f542dc28 user-country/user-country-ipv6.csv
430cb5aaf6a6f5e23f5a25c99a408b484d7137dd8864a73800420caa20f381bf origin-asn/origin-asn-ipv4.csv
52f98dad864d222d51efce2107e53eefc81d665624e560bf9670ed1004508d3d origin-asn/origin-asn-ipv6.csv
EOF
gcc -O2 -Wall -o "$ROOT/usr/local/bin/lantern-where" lantern/where.c
"$ROOT/usr/local/bin/lantern-where" build /tmp/ipdb/where.db /tmp/ipdb/user-country-ipv4.csv /tmp/ipdb/user-country-ipv6.csv \
    /tmp/ipdb/origin-asn-ipv4.csv /tmp/ipdb/origin-asn-ipv6.csv
xz -6e -T0 -c /tmp/ipdb/where.db > "$ROOT/usr/local/lib/golem/where.db.xz"; echo "$IPDB" > "$ROOT/usr/local/lib/golem/where.version"
LANTERN_WHERE=/tmp/ipdb/where.db "$ROOT/usr/local/bin/lantern-where" 140.82.112.3 | grep -q 'GitHub.*|US$' \
    || { echo "The company-and-country list doesn't work"; exit 1; }
echo "Company-and-country list: $(du -k "$ROOT/usr/local/lib/golem/where.db.xz" | cut -f1) KB packed ($IPDB)" | tee -a "$OUT/parts-received.txt"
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

# The map (MAP.md's machine part): every file the cook made, its fingerprint, room and source; the filled
# MAP.md goes in as the Mask's built-in map (/usr/local/share/golem/MAP.md). Only reports for now.
grub-mkstandalone -O x86_64-efi -o /tmp/BOOTX64.EFI "boot/grub/grub.cfg=files/grub.cfg"     # (the boot menu, for step 6)
[ -s /MAP.md ] || { echo "MAP.md wasn't handed to the kitchen (cook.yml)"; exit 1; }
MAP_STRICT=1 sh map/make-map.sh "$ROOT" "$OUT" /MAP.md /tmp/owners.txt /tmp/key /tmp/BOOTX64.EFI
# The Mask's start check: the fingerprint of every system file (/usr), and the fingerprint of that list,
# kept outside the lock in the start room (golem/a.sum), so a changed file or list shows at the start.
mkdir -p "$ROOT/usr/local/lib/golem"
(cd "$ROOT" && find etc -type f | sort) > "$ROOT/usr/local/lib/golem/system-etc.txt"     # (mask audit)
# The built-in map (the map is the law): every system file's fingerprint (system.sha256, below) and /etc's
# programs; MAP.md itself goes along, for reading.
(cd "$ROOT" && find ./etc -type f -perm -u+x -print0 | sort -z | xargs -0 -r sha256sum) > "$ROOT/usr/local/lib/golem/system-etc-programs.sha256"
cp MAP.md "$ROOT/usr/local/share/golem/MAP.md"
# Every guide (docs/), for "guide" and FATE's search; the same files go into GOLEMBOX/guides below, readable from
# Windows or a phone when GOLEM2.0 won't start.
mkdir -p "$ROOT/usr/local/share/golem/guides" && cp docs/*.md "$ROOT/usr/local/share/golem/guides/"
(cd "$ROOT" && find ./usr -type f ! -path ./usr/local/lib/golem/system.sha256 -print0 | sort -z | xargs -0 sha256sum) \
    > "$ROOT/usr/local/lib/golem/system.sha256"
sha256sum "$ROOT/usr/local/lib/golem/system.sha256" | cut -d' ' -f1 > /tmp/a.sum
echo "System files fingerprinted: $(wc -l < "$ROOT/usr/local/lib/golem/system.sha256")"
echo "== Step 6: make the start room (256 MB): the boot menu, and each room's kernel and starter pack"
# (The rooms are locked with your password, so what starts them must sit outside the lock, here.)
mkfs.vfat -F 32 -s 1 -C -n GOLEMSTART /tmp/start.img 262144
mmd   -i /tmp/start.img ::/EFI ::/EFI/BOOT ::/golem ::/golem/a ::/golem/b
mcopy -i /tmp/start.img /tmp/BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI
mcopy -i /tmp/start.img "$(readlink -f "$ROOT/boot/vmlinuz")" ::/golem/a/vmlinuz
mcopy -i /tmp/start.img "$(readlink -f "$ROOT/boot/initramfs.img")" ::/golem/a/initramfs.img
mcopy -i /tmp/start.img /tmp/a.sum ::/golem/a.sum
sh files/grubenv.sh 0 > /tmp/grubenv && mcopy -i /tmp/start.img /tmp/grubenv ::/golem/grubenv   # (the boot menu's "last start" note)
echo "Start room: kernel $(du -m "$(readlink -f "$ROOT/boot/vmlinuz")" | cut -f1) MB, starter pack $(du -m "$(readlink -f "$ROOT/boot/initramfs.img")" | cut -f1) MB (per room)" | tee -a "$OUT/parts-received.txt"
# The letterbox (small here): a normal room Windows can open. Holds the boot diary, takes your token file,
# and carries the Golem Key app (GOLEM-KEY.cmd + golem-key/). Just big enough for them here: the first
# start turns it into the 32 GB exFAT letterbox (see files/start); this small one is FAT32 so the cook can write it.
# It also carries the packs (Echo's engine, GADA's helpers), so nothing has to come from the internet.
mkdir -p /tmp/packs && cp "$OUT/echo-pack.tar.xz" "$OUT/gada-pack.tar.xz" /tmp/packs/
BOX=$(( $(du -sm /tmp/key | cut -f1) + $(du -sm /tmp/packs | cut -f1) + 40 )); echo "Letterbox in the pendrive file: ${BOX} MB"   # fixed: 40 MB to spare for the diary and the token file
mkfs.vfat -F 32 -C -n GOLEMBOX /tmp/box.img $(( BOX * 1024 ))   # fixed: KB in a MB (a unit)
mcopy -s -i /tmp/box.img /tmp/key/GOLEM-KEY.cmd /tmp/key/golem-key /tmp/packs ::/
printf 'This is GOLEM2.0s letterbox.\r\n- GOLEM-DIARY.TXT: what GOLEM2.0 found on its last start.\r\n- To give GOLEM2.0 your GitHub token: save it here as github-token.txt.\r\n  On the next start it is moved somewhere safe and deleted from here.\r\n- GOLEM-KEY.cmd: double-click it in Windows to run GOLEM2.0 inside Windows (the Golem Key app).\r\n  Start GOLEM2.0 once from the boot menu first: that prepares it.\r\n' > /tmp/readme.txt
mcopy -i /tmp/box.img /tmp/readme.txt ::/README.TXT
mmd -i /tmp/box.img ::/guides && mcopy -i /tmp/box.img docs/*.md ::/guides/    # (the guides, readable from Windows)

echo "== Step 7: make the system room (1 GB, room to grow)"
USED=$(du -xsm "$ROOT" | cut -f1); echo "Inside: ${USED} MB of 1024 MB"
[ "$USED" -lt 900 ] || { echo "Too big for a 1 GB room!"; exit 1; }
# (Two newer ext4 features are switched off, because the boot menu can't read them.)
# 992 MB: the last 32 MB of the 1 GB room hold its lock (made on the first start, or by update).
mkfs.ext4 -q -m 0 -O ^metadata_csum_seed,^orphan_file -L GOLEMSYS -d "$ROOT" /tmp/system.img 992M
cp /tmp/system.img "$OUT/system.img"       # also kept alone: this is what "update" downloads

echo "== Step 8: the pendrive file: start room + system room A + empty room B + letterbox"
# (Your data room is made on the pendrive itself, on the first start.)
truncate -s $(( 2305 + BOX + 2 ))M "$OUT/golem2.img"      # rooms + letterbox + 2 MB for the table's backup
sfdisk -q "$OUT/golem2.img" <<EOF
label: gpt
start=1MiB,    size=256MiB,  type=uefi,  name=golem-start
start=257MiB,  size=1024MiB, type=linux, name=golem-a
start=1281MiB, size=1024MiB, type=linux, name=golem-b
start=2305MiB, size=${BOX}MiB, type=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7, name=golem-box
EOF
dd if=/tmp/start.img  of="$OUT/golem2.img" bs=1M seek=1  conv=notrunc status=none
dd if=/tmp/system.img of="$OUT/golem2.img" bs=1M seek=257 conv=notrunc status=none
dd if=/tmp/box.img    of="$OUT/golem2.img" bs=1M seek=2305 conv=notrunc status=none

echo "== Step 9: squeeze it for download"
xz -T0 -6 "$OUT/golem2.img"
xz -T0 -6 "$OUT/system.img"
(cd "$OUT" && sha256sum system.img.xz > system.img.sha256)
ls -lh "$OUT"
echo "== Done: golem2.img.xz is ready."
