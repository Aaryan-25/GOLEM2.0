#!/bin/sh
# Builds GOLEM2.0's graphics from source code, with only what's on our lists:
#   (v1044) Void's own Mesa with every driver, SDL3 with Wayland and wlroots come from parts.txt; here:
#   Lantern (desktop/: the compositor and its menu), the Needle (Lite XL + needle/), golem-input, the letters
# Everything goes into /usr/local, so it's clearly ours and separate from Void's parts.
set -e
ROOT=$1; HERE=$(pwd); J=$(nproc)

echo "-- graphics: Void's own Mesa (every driver), SDL3 (Wayland) and wlroots are in parts.txt; their headers here (kitchen only)"
xbps-install -y meson ninja pkg-config git python3 wlroots0.19-devel wayland-devel wayland-protocols libxkbcommon-devel \
    SDL3-devel MesaLib-devel libglvnd-devel freetype-devel pcre2-devel lua54-devel >/dev/null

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

echo "-- Lantern, the desktop (desktop/): lantern-desktop and lantern-menu (the WAR guard keeps the name lantern)"
meson setup /tmp/desktop desktop --prefix=/usr/local >/tmp/desktop.log 2>&1 && ninja -C /tmp/desktop >>/tmp/desktop.log 2>&1 \
    || { tail -n 40 /tmp/desktop.log; exit 1; }
DESTDIR="$ROOT" ninja -C /tmp/desktop install >/dev/null
mkdir -p "$ROOT/usr/local/share/lantern"; cp desktop/lantern.conf "$ROOT/usr/local/share/lantern/lantern.conf"
echo "-- The Needle: Lite XL 2.1.8 (pinned) with the CRT screen in its core (needle/core), and its mods"
LXL=0af4dae0e2748d6afe7bded41c13d96f627cb520
rm -rf /tmp/lite-xl; git init -q /tmp/lite-xl; git -C /tmp/lite-xl fetch -q --depth 1 https://github.com/lite-xl/lite-xl "$LXL"
git -C /tmp/lite-xl checkout -q FETCH_HEAD
[ "$(git -C /tmp/lite-xl rev-parse HEAD)" = "$LXL" ] || { echo "Lite XL's source isn't the pinned one"; exit 1; }
python3 needle/core/patch.py /tmp/lite-xl
(cd /tmp/lite-xl && meson setup build --prefix=/usr/local --buildtype=release -Drenderer=true -Duse_system_lua=true >/tmp/needle.log 2>&1 \
    && ninja -C build >>/tmp/needle.log 2>&1) || { tail -n 40 /tmp/needle.log; exit 1; }
DESTDIR="$ROOT" ninja -C /tmp/lite-xl/build install >/dev/null
gcc -O2 -fPIC -Ineedle/vendor/terminal/src needle/vendor/terminal/src/*.c -shared -o /tmp/libterminal.so -lutil
N="$ROOT/usr/local/share/needle/default"; rm -rf "$N"; mkdir -p "$N"; cp -r needle/default/. "$N/"
cp /tmp/libterminal.so "$N/mods/terminal/libterminal.so"
sed "s|/run/current-system/sw/share/needle/default|/usr/local/share/needle/default|" needle/bin/needle > "$ROOT/usr/local/bin/needle"
sed "s|/run/current-system/sw/share/needle/default|/usr/local/share/needle/default|" needle/bin/needle-crt > "$ROOT/usr/local/bin/needle-crt"
chmod 755 "$ROOT/usr/local/bin/needle" "$ROOT/usr/local/bin/needle-crt"
echo "-- golem-input (idle, lock, the panic and rescue keys) and the panel's pages (Lantern's live pages run them)"
gcc -O2 -Wall -o "$ROOT/usr/local/bin/golem-input" panel/golem-input.c
mkdir -p "$ROOT/usr/local/lib/golem"
install -m 755 panel/pages "$ROOT/usr/local/lib/golem/pages"
install -m 755 panel/golem-watch "$ROOT/usr/local/bin/golem-watch"

# Let programs find the libraries in /usr/local/lib.
mkdir -p "$ROOT/etc/ld.so.conf.d"; echo /usr/local/lib > "$ROOT/etc/ld.so.conf.d/golem.conf"
ldconfig -r "$ROOT"
rm -rf "$ROOT/usr/local/include" "$ROOT/usr/local/lib/pkgconfig" "$ROOT/usr/local/lib/cmake" "$ROOT/usr/local/share/pkgconfig"
echo "-- Lantern and the Needle added: lantern $(du -h "$ROOT/usr/local/bin/lantern-menu" | cut -f1), the Needle $(du -sh "$ROOT/usr/local/share/lite-xl" 2>/dev/null | cut -f1)"
