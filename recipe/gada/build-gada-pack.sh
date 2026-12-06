#!/bin/sh
# While cooking: GADA's helpers, a separate download fetched only on first use, after my yes (gada-get):
#   Git (from Void's signed shop), the C language helper clangd (LLVM, from Void's signed shop), and the
#   debugger gdb (built here from GNU's pinned release, without Python: GOLEM2.0's base stays Python-free).
# The programs go in bin/, every library they need that the base doesn't have goes in lib/ (found through
# $ORIGIN, nothing touches /usr). Kept between cooks (cook.yml).
# 📝 taken from Git, LLVM (clangd), GDB.
# Use: build-gada-pack.sh OUT SHOP ROOT  ->  OUT/gada-pack.tar.xz (+ .sha256)
set -e
OUT=$1; SHOP=$2; ROOT=$3
GV=16.3; GSUM=bcfcd095528a987917acf9fff3f1672181694926cc18d609c99d0042c00224c5
KEEP=/downloads-gada/gada-$GV-$(sha256sum "$0" | cut -c1-12).tar
if [ ! -s "$KEEP" ]; then
    xbps-install -y gcc make gmp-devel mpfr-devel ncurses-devel zlib-devel expat-devel texinfo bison flex patchelf curl xz >/dev/null
    P=/tmp/gada-pack; R=/tmp/gada-root; rm -rf "$P" "$R"; mkdir -p "$P/bin" "$P/lib" "$P/libexec" "$R/var/db/xbps/keys" "$R/etc/xbps.d"
    # Git and clangd from the shop (signatures checked by xbps); never Python
    cp /var/db/xbps/keys/* "$R/var/db/xbps/keys/"; echo "ignorepkg=python3" > "$R/etc/xbps.d/no-python.conf"
    XBPS_ARCH=x86_64 xbps-install -Sy -r "$R" -R "$SHOP" git clang-tools-extra >/tmp/gada-xbps.log 2>&1 || { tail -n 20 /tmp/gada-xbps.log; exit 1; }
    cp "$R/usr/bin/git" "$R/usr/bin/clangd" "$P/bin/"
    mkdir -p "$P/libexec/git-core"; for h in git-remote-http git-remote-https; do cp "$R/usr/libexec/git-core/$h" "$P/libexec/git-core/"; done
    mkdir -p "$P/lib/clang"; cp -a "$R/usr/lib/clang/"* "$P/lib/clang/" 2>/dev/null || true    # clangd's own headers
    # gdb from GNU's release (fingerprint-checked), no Python
    curl -sSfL --retry 3 -o /tmp/gdb.tar.xz "https://mirrors.kernel.org/gnu/gdb/gdb-$GV.tar.xz"
    echo "$GSUM  /tmp/gdb.tar.xz" | sha256sum -c - >/dev/null || { echo "gdb's source isn't the pinned one"; exit 1; }
    rm -rf /tmp/gdb-$GV; tar -C /tmp -xJf /tmp/gdb.tar.xz
    (cd /tmp/gdb-$GV && mkdir -p b && cd b && ../configure --prefix=/usr --without-python --without-guile --disable-werror \
        --disable-nls --disable-sim --disable-gdbserver --with-system-zlib >/tmp/gdb-conf.log 2>&1 \
        && make -j"$(nproc)" all-gdb >/tmp/gdb-make.log 2>&1) || { tail -n 30 /tmp/gdb-conf.log /tmp/gdb-make.log; exit 1; }
    cp /tmp/gdb-$GV/b/gdb/gdb "$P/bin/"
    # the libraries each needs that GOLEM2.0's base doesn't have
    need() {   # need PROGRAM: its libraries (looked up in the shop's room first, then the kitchen's)
        LD_LIBRARY_PATH=$R/usr/lib /lib64/ld-linux-x86-64.so.2 --list "$1" > /tmp/need.txt || { cat /tmp/need.txt; echo "$1 can't find its libraries"; exit 1; }
        ! grep -q 'not found' /tmp/need.txt || { cat /tmp/need.txt; exit 1; }
        awk '/=> \//{print $3}' /tmp/need.txt | while read -r l; do
            b=$(basename "$l"); [ -e "$ROOT/usr/lib/$b" ] || [ -e "$P/lib/$b" ] || cp -L "$l" "$P/lib/$b"; done
    }
    for x in "$R/usr/bin/git" "$R/usr/bin/clangd" "$R/usr/libexec/git-core/git-remote-http" "$R/usr/libexec/git-core/git-remote-https" "$P/bin/gdb"; do need "$x"; done
    LD_LIBRARY_PATH=$P/lib "$P/bin/clangd" --version >/dev/null || { echo "clangd doesn't start from the pack"; exit 1; }
    strip "$P/bin/"* "$P/libexec/git-core/"* 2>/dev/null || true
    for x in "$P/bin/"*; do patchelf --set-rpath '$ORIGIN/../lib' "$x"; done
    for x in "$P/libexec/git-core/"*; do patchelf --set-rpath '$ORIGIN/../../lib' "$x"; done
    for x in "$P/lib/"*.so*; do [ -f "$x" ] && patchelf --set-rpath '$ORIGIN' "$x" 2>/dev/null || true; done
    printf 'git %s\nclangd %s\ngdb %s\n' "$(xbps-query -r "$R" -p pkgver git)" "$(xbps-query -r "$R" -p pkgver clang-tools-extra)" "$GV" > "$P/VERSION"
    mkdir -p /downloads-gada; tar -C "$P" -cf "$KEEP" .
fi
mkdir -p "$OUT"; xz -T0 -6 -c "$KEEP" > "$OUT/gada-pack.tar.xz"
(cd "$OUT" && sha256sum gada-pack.tar.xz > gada-pack.sha256)
echo "GADA's helpers (separate download): $(du -m "$OUT/gada-pack.tar.xz" | cut -f1) MB: $(tar -xOf "$KEEP" ./VERSION | tr '\n' ' ')"
