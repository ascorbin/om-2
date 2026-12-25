#!/bin/sh
# OM-2 as one page: build/web/index.html (needs clang and wasm-ld)
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build/web
clang --target=wasm32 -O2 -ffast-math -fno-finite-math-only -nostdlib -mbulk-memory -Wl,--no-entry -Wl,--export-memory -Wl,-z,stack-size=65536 -o build/om2.wasm core/*.c port/web/web.c
python3 -c "import base64; p=open('port/web/page.html').read(); open('build/web/index.html','w').write(p.replace('@@WASM@@', base64.b64encode(open('build/om2.wasm','rb').read()).decode()))"
ls -l build/web/index.html
