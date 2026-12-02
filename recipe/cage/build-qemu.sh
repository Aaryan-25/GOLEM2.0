#!/bin/sh
# While cooking: the cages' engine, our own small QEMU (only the x86_64 pretend computer, no screens,
# with KVM and its own private network for when a cage may go online). Built from QEMU's source at one
# pinned version (its commit is checked); kept between cooks (cook.yml) because building takes a while.
# Use: build-qemu.sh ROOT     puts qemu-system-x86_64 in ROOT/usr/local/bin and its few files in
#                             ROOT/usr/local/share/qemu
set -e
ROOT=$1
QV=v11.1.4; QC=d82d183997549b1c62836a19621dad1cb48fbaf5
KEEP=/downloads-qemu/qemu-$QC-$(sha256sum "$0" | cut -c1-12).tar
if [ ! -s "$KEEP" ]; then
    xbps-install -y bash glib-devel pixman-devel libslirp-devel meson ninja python3 pkg-config flex bison zlib-devel git >/dev/null
    rm -rf /tmp/qemu && git clone -q --depth 1 --branch "$QV" https://github.com/qemu/qemu /tmp/qemu
    [ "$(git -C /tmp/qemu rev-parse HEAD)" = "$QC" ] || { echo "QEMU's source isn't the pinned one"; exit 1; }
    cd /tmp/qemu
    ./configure --prefix=/usr/local --target-list=x86_64-softmmu --without-default-features \
        --enable-kvm --enable-tcg --enable-slirp --disable-docs --disable-werror >/tmp/qemu-configure.log 2>&1 \
        || { tail -n 30 /tmp/qemu-configure.log; exit 1; }
    make -j"$(nproc)" >/tmp/qemu-make.log 2>&1 || { tail -n 30 /tmp/qemu-make.log; exit 1; }
    rm -rf /tmp/qemu-out; make install DESTDIR=/tmp/qemu-out >/dev/null
    mkdir -p /downloads-qemu; tar -C /tmp/qemu-out -cf "$KEEP" .
    cd - >/dev/null
fi
rm -rf /tmp/qemu-out; mkdir -p /tmp/qemu-out; tar -C /tmp/qemu-out -xf "$KEEP"
mkdir -p "$ROOT/usr/local/bin" "$ROOT/usr/local/share/qemu"
cp /tmp/qemu-out/usr/local/bin/qemu-system-x86_64 "$ROOT/usr/local/bin/"
strip "$ROOT/usr/local/bin/qemu-system-x86_64" 2>/dev/null || true
# Only what a cage needs to start: the PC's firmware and the Linux loader.
for f in bios-256k.bin linuxboot_dma.bin kvmvapic.bin; do cp "/tmp/qemu-out/usr/local/share/qemu/$f" "$ROOT/usr/local/share/qemu/"; done
echo "Cage engine: QEMU $QV, $(du -m "$ROOT/usr/local/bin/qemu-system-x86_64" | cut -f1) MB"
