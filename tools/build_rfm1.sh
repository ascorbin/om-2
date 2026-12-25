#!/bin/sh
# Builds build/om2-X.Y.rfm1: the core as a WebAssembly module behind the fm1core ABI (port/rfm1), the file RemoteFM1 and
# other .rfm1 hosts load. Needs clang 18 or newer with the wasm32 target and wasm-ld. No emscripten, no libc.
# Commit first: the file names the commit it was built from.
set -e
cd "$(dirname "$0")/.."
mkdir -p build
V="$(sed -n 's/^#define OM2_VERSION "\([^"]*\)".*/\1/p' core/om2.h)"
clang --target=wasm32 -std=gnu99 -O2 -ffast-math -fno-finite-math-only -ffreestanding -fno-builtin -nostdlib \
    -mnontrapping-fptoint -mbulk-memory -msign-ext -mmutable-globals -mno-reference-types -mno-multivalue \
    -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=131072 -Wl,--initial-memory=8388608 -Wl,--max-memory=8388608 \
    core/*.c port/rfm1/rfm1.c -o build/om2-core.wasm
python3 tools/pack_rfm1.py --version "$V"
