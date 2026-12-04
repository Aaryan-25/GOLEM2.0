#!/bin/sh
# While cooking: Echo's engine, a separate download (not part of the base system): llama.cpp (the brains)
# and whisper.cpp (voice notes to text), both from one pinned commit each (checked), built for any
# x86 laptop (the right speed-up is picked on each processor: the Dell's and the Asus's differ).
# Kept between cooks (cook.yml). Use: build-echo.sh OUT   ->  OUT/echo-pack.tar.xz (+ .sha256)
set -e
OUT=$1
LV=b12931; LC=cdaf1d9e8741c7e859ff88ed99d737737d3e2a64
WV=v1.9.6; WC=96ec4d9823e9d0211944172da35f9f29134af990
KEEP=/downloads-echo/echo-$LC-$WC-$(sha256sum "$0" | cut -c1-12).tar
if [ ! -s "$KEEP" ]; then
    xbps-install -y cmake git gcc make bash >/dev/null
    P=/tmp/echo-pack; rm -rf "$P" /tmp/llama /tmp/whisper; mkdir -p "$P/bin"
    git clone -q --depth 1 --branch "$LV" https://github.com/ggml-org/llama.cpp /tmp/llama
    [ "$(git -C /tmp/llama rev-parse HEAD)" = "$LC" ] || { echo "llama.cpp's source isn't the pinned one"; exit 1; }
    cmake -S /tmp/llama -B /tmp/llama/b -DCMAKE_BUILD_TYPE=Release -DGGML_NATIVE=OFF -DGGML_BACKEND_DL=ON \
        -DGGML_CPU_ALL_VARIANTS=ON -DBUILD_SHARED_LIBS=ON -DLLAMA_CURL=OFF -DLLAMA_BUILD_TESTS=OFF \
        -DLLAMA_BUILD_EXAMPLES=OFF -DLLAMA_BUILD_SERVER=OFF -DCMAKE_BUILD_RPATH='$ORIGIN' -DCMAKE_INSTALL_RPATH='$ORIGIN' >/tmp/llama-cmake.log 2>&1 \
        || { tail -n 30 /tmp/llama-cmake.log; exit 1; }
    cmake --build /tmp/llama/b -j"$(nproc)" --target llama-completion llama-quantize >/tmp/llama-make.log 2>&1 \
        || { tail -n 30 /tmp/llama-make.log; exit 1; }
    # (the programs and their libraries side by side: the processor-specific parts are found next to them)
    cp /tmp/llama/b/bin/llama-completion /tmp/llama/b/bin/llama-quantize "$P/bin/"
    find /tmp/llama/b -name '*.so*' -exec cp -a {} "$P/bin/" \;
    git clone -q --depth 1 --branch "$WV" https://github.com/ggml-org/whisper.cpp /tmp/whisper
    [ "$(git -C /tmp/whisper rev-parse HEAD)" = "$WC" ] || { echo "whisper.cpp's source isn't the pinned one"; exit 1; }
    cmake -S /tmp/whisper -B /tmp/whisper/b -DCMAKE_BUILD_TYPE=Release -DGGML_NATIVE=OFF -DBUILD_SHARED_LIBS=OFF \
        -DWHISPER_BUILD_TESTS=OFF -DWHISPER_SDL2=OFF >/tmp/whisper-cmake.log 2>&1 || { tail -n 30 /tmp/whisper-cmake.log; exit 1; }
    cmake --build /tmp/whisper/b -j"$(nproc)" --target whisper-cli >/tmp/whisper-make.log 2>&1 || { tail -n 30 /tmp/whisper-make.log; exit 1; }
    cp /tmp/whisper/b/bin/whisper-cli "$P/bin/"
    strip "$P/bin/"* 2>/dev/null || true
    # llama.cpp's own converter (and its gguf-py), for the Lab's "Make an Echo from this" (run only in the Lab's room)
    mkdir -p "$P/lab-tools"; cp /tmp/llama/convert_hf_to_gguf.py "$P/lab-tools/"; cp -r /tmp/llama/gguf-py "$P/lab-tools/gguf-py"
    printf 'llama.cpp %s (%s)\nwhisper.cpp %s (%s)\n' "$LV" "$LC" "$WV" "$WC" > "$P/VERSION"
    mkdir -p /downloads-echo; tar -C "$P" -cf "$KEEP" .
fi
mkdir -p "$OUT"; xz -T0 -6 -c "$KEEP" > "$OUT/echo-pack.tar.xz"
(cd "$OUT" && sha256sum echo-pack.tar.xz > echo-pack.sha256)
echo "Echo's engine (separate download): $(du -m "$OUT/echo-pack.tar.xz" | cut -f1) MB, $(tar -tf "$KEEP" | grep -c .) files"
