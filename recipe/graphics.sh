#!/bin/sh
# Builds GOLEM2.0's graphics from source code, with only what's on our lists:
#   Mesa  (talks to the graphics chip) : Intel drivers + a software fallback, nothing else
#   SDL   (windows, keyboard, drawing)  : straight to the screen (KMSDRM), no X11/Wayland
#   the panel itself (panel/panel.c)
# Everything goes into /usr/local, so it's clearly ours and separate from Void's parts.
set -e
ROOT=$1; HERE=$(pwd); J=$(nproc)

echo "-- graphics cooking tools (kitchen only)"
xbps-install -y meson ninja pkg-config python3-Mako python3-yaml python3-packaging bison flex \
    libdrm-devel expat-devel zlib-devel libzstd-devel eudev-libudev-devel cmake git >/dev/null

echo "-- Mesa: only the drivers in graphics-drivers.txt"
MESA=mesa-23.3.6   # the last version whose Intel driver builds without the big LLVM helper
curl -sSfL -o /tmp/$MESA.tar.xz https://archive.mesa3d.org/$MESA.tar.xz
echo "cd3d6c60121dea73abbae99d399dc2facaecde1a8c6bd647e6d85410ff4b577b  /tmp/$MESA.tar.xz" | sha256sum -c -   # stop if the source was changed
tar -xJf /tmp/$MESA.tar.xz -C /tmp
DRIVERS=$(sed 's/#.*//' graphics-drivers.txt | tr -s ' \n' ',' | sed 's/^,//; s/,$//')
echo "Mesa drivers: $DRIVERS"
cd /tmp/$MESA
meson setup build --prefix=/usr/local --libdir=lib --buildtype=release \
    -Dplatforms= -Dglx=disabled -Degl=enabled -Dgbm=enabled -Dgles1=disabled -Dgles2=enabled \
    -Dgallium-drivers="$DRIVERS" -Dvulkan-drivers= -Dllvm=disabled -Dshared-llvm=disabled \
    -Dvideo-codecs= -Dgallium-va=disabled -Dgallium-vdpau=disabled -Dgallium-xa=disabled \
    -Dgallium-nine=false -Dgallium-opencl=disabled -Dgallium-rusticl=false -Dintel-clc=disabled -Dmicrosoft-clc=disabled \
    -Dbuild-tests=false -Dvalgrind=disabled -Dlibunwind=disabled -Dlmsensors=disabled \
    -Dzstd=enabled -Dexpat=enabled -Dxmlconfig=disabled >/tmp/mesa-setup.log 2>&1 \
    || { tail -n 40 /tmp/mesa-setup.log; exit 1; }
ninja -C build -j"$J" >/tmp/mesa-build.log 2>&1 || { tail -n 60 /tmp/mesa-build.log; exit 1; }
DESTDIR="$ROOT" ninja -C build install >/dev/null
ninja -C build install >/dev/null          # also into the kitchen, so SDL can be built against it
cd "$HERE"

echo "-- SDL: straight to the screen only"
rm -rf /tmp/SDL; git clone -q --depth 1 --branch release-3.2.10 https://github.com/libsdl-org/SDL /tmp/SDL
# Pinned: the release's exact commit (its fingerprint); stop if the tag was moved to other code.
[ "$(git -C /tmp/SDL rev-parse HEAD)" = 877399b2b2cf21e67554ed9046410f268ce1d1b2 ] || { echo "SDL's source isn't the pinned one"; exit 1; }
echo "SDL source: $(git -C /tmp/SDL rev-parse HEAD)"
cmake -S /tmp/SDL -B /tmp/SDL/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local \
    -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_PREFIX_PATH=/usr/local -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_STATIC=OFF \
    -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_KMSDRM=ON -DSDL_OPENGLES=ON -DSDL_OPENGL=OFF -DSDL_VULKAN=OFF \
    -DSDL_GPU=OFF -DSDL_CAMERA=OFF -DSDL_AUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_PULSEAUDIO=OFF -DSDL_JACK=OFF \
    -DSDL_SNDIO=OFF -DSDL_ALSA=OFF -DSDL_DBUS=OFF -DSDL_IBUS=OFF -DSDL_LIBUDEV=ON \
    >/tmp/sdl.log 2>&1 || { tail -n 40 /tmp/sdl.log; exit 1; }
ninja -C /tmp/SDL/build -j"$J" >>/tmp/sdl.log 2>&1 || { tail -n 40 /tmp/sdl.log; exit 1; }
DESTDIR="$ROOT" ninja -C /tmp/SDL/build install >/dev/null
ninja -C /tmp/SDL/build install >/dev/null

echo "-- GOLEM's letters (the Council, 3 Dec), each pinned and fingerprint-checked; their licences go with them"
#   Grenze Gotisch Black (Omnibus-Type, OFL): everywhere.  Cutive Mono (OFL): GADA's code.
#   Hindi/Sanskrit: Ek Type's Jaini (OFL), made heavier here by FontForge and renamed Golem Jaini Heavy.
#   📝 taken from Grenze Gotisch, Jaini, Cutive Mono (fonts) and HarfBuzz (joining Devanagari letters).
xbps-install -y fontforge harfbuzz-devel >/dev/null
G=$ROOT/usr/local/share/golem; mkdir -p "$G/licences"
GF=https://raw.githubusercontent.com/google/fonts/659809eda7ec80537c26fcc286990c183a71dab0/ofl
GG=https://raw.githubusercontent.com/Omnibus-Type/Grenze-Gotisch/7b5eac166bc3b2a519f98b5c124cb7a11670cc7b
getf() {   # getf URL FILE SHA256
    curl -sSfL --retry 3 -o "$2" "$1"; echo "$3  $2" | sha256sum -c - >/dev/null || { echo "$2 isn't the pinned one"; exit 1; }
}
getf "$GG/fonts/ttf/GrenzeGotisch-Black.ttf" "$G/GrenzeGotisch-Black.ttf" 7b6a7c26a20c730161c439c7a32e57903dbbccf92ef0ce8a576efc7328d14da5
getf "$GG/OFL.txt" "$G/licences/GrenzeGotisch-OFL.txt" bca29af2c3c9e142d11f523f414902ab8fb9ab8ffa3c34c63b6b72aa4e7d6acc
getf "$GF/cutivemono/CutiveMono-Regular.ttf" "$G/CutiveMono-Regular.ttf" 96a36a00079058684982f61ee334323f8b501d7b68dcecd6049a4f9177e3a62c
getf "$GF/jaini/Jaini-Regular.ttf" /tmp/Jaini-Regular.ttf 67224e60cafa27291c4b03cd907ca61ec678ba59fc1743af89da4472ea50d5c7
getf "$GF/jaini/OFL.txt" "$G/licences/Jaini-OFL.txt" 5f716b45b3d7c1e206a6a40da96208f151c1fcd33d7de578b88124d1ae341ec3
fontforge -lang=ff -script fonts/heavy.pe /tmp/Jaini-Regular.ttf "$G/GolemJaini-Heavy.ttf" 2>/tmp/fontforge.log \
    || { tail -n 20 /tmp/fontforge.log; exit 1; }
[ -s "$G/GolemJaini-Heavy.ttf" ] || { echo "Golem Jaini Heavy wasn't made"; exit 1; }
printf 'Golem Jaini Heavy: Ek Type'"'"'s Jaini (OFL), made heavier with FontForge (%s) by recipe/fonts/heavy.pe, renamed as the OFL asks.\n' \
    "$(fontforge -version 2>/dev/null | grep -m1 -i version | tr -d '\n')" > "$G/licences/GolemJaini-Heavy-README.txt"
echo "Letters: $(cd "$G" && sha256sum GrenzeGotisch-Black.ttf CutiveMono-Regular.ttf GolemJaini-Heavy.ttf | cut -c1-16 | tr '\n' ' ')"
# stb (stb_truetype draws the letters, stb_image reads look packs' pictures; public domain or MIT): pinned
# to one commit (the one every test so far used), fetched by that commit alone.
STB=6b5799bae8a1fe3792691ef4b72ae26434c3e799
rm -rf /tmp/stb; git init -q /tmp/stb; git -C /tmp/stb fetch -q --depth 1 https://github.com/nothings/stb "$STB"
git -C /tmp/stb checkout -q FETCH_HEAD
[ "$(git -C /tmp/stb rev-parse HEAD)" = "$STB" ] || { echo "stb's source isn't the pinned one"; exit 1; }
echo "stb source: $(git -C /tmp/stb rev-parse HEAD)"

echo "-- The panel"
gcc -O2 -Wall -o "$ROOT/usr/local/bin/panel" panel/panel.c -I/tmp/stb \
    $(PKG_CONFIG_PATH=/usr/local/lib/pkgconfig pkg-config --cflags --libs sdl3 harfbuzz) -lm
echo "-- GADA, the editor and terminal (item 6): code in Cutive Mono, menus in GOLEM's letters"
gcc -O2 -Wall -Wno-misleading-indentation -o "$ROOT/usr/local/bin/gada" gada/gada.c -I/tmp/stb \
    $(PKG_CONFIG_PATH=/usr/local/lib/pkgconfig pkg-config --cflags --libs sdl3 harfbuzz) -lm -lutil
# Its pages (one shell file, one template), and its helpers: idle/keys/look (C) and the red alert.
gcc -O2 -Wall -o "$ROOT/usr/local/bin/golem-input" panel/golem-input.c
mkdir -p "$ROOT/usr/local/lib/golem"
install -m 755 panel/pages "$ROOT/usr/local/lib/golem/pages"
install -m 755 panel/start-pages "$ROOT/usr/local/lib/golem/start-pages"
install -m 755 panel/golem-watch "$ROOT/usr/local/bin/golem-watch"

# Let programs find the libraries in /usr/local/lib.
mkdir -p "$ROOT/etc/ld.so.conf.d"; echo /usr/local/lib > "$ROOT/etc/ld.so.conf.d/golem.conf"
ldconfig -r "$ROOT"
rm -rf "$ROOT/usr/local/include" "$ROOT/usr/local/lib/pkgconfig" "$ROOT/usr/local/lib/cmake" "$ROOT/usr/local/share/pkgconfig"
echo "-- Graphics added: $(du -sh "$ROOT/usr/local/lib" | cut -f1) of libraries, panel $(du -h "$ROOT/usr/local/bin/panel" | cut -f1)"
