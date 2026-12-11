#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Reproducible build of LibRaw for WebAssembly. Run inside emscripten/emsdk:$EMSDK_VERSION.
set -euo pipefail

LIBRAW_VERSION="0.22.3"
LIBRAW_SHA256="7edf96c5b70cff88980a02ab0fc8af125cb6a4a377985573c654439d9d02355c"

root="$(cd "$(dirname "$0")" && pwd)"
work="$root/work"
dist="$root/dist"
rm -rf "$work" "$dist"
mkdir -p "$work" "$dist"

curl -sSL -o "$work/libraw.tar.gz" \
  "https://github.com/LibRaw/LibRaw/archive/refs/tags/${LIBRAW_VERSION}.tar.gz"
echo "${LIBRAW_SHA256}  $work/libraw.tar.gz" | sha256sum -c -
tar -xzf "$work/libraw.tar.gz" -C "$work"
src="$work/LibRaw-${LIBRAW_VERSION}"

# The library's own object list (Makefile.dist LIB_OBJECTS), so aggregate *_ph.cpp files are not
# compiled twice. The GPL demosaic packs are not part of LibRaw's sources; nothing enables them.
mapfile -t objects < <(sed -n '/^LIB_OBJECTS=/,/^$/p' "$src/Makefile.dist" | grep -o 'object/[a-z0-9_]*\.o' | sed 's#object/##; s#\.o$##')
sources=()
for name in "${objects[@]}"; do
  found="$(find "$src/src" -name "$name.cpp" | head -n 1)"
  [ -n "$found" ] || { echo "missing source for $name" >&2; exit 1; }
  sources+=("$found")
done

export SOURCE_DATE_EPOCH=0
em++ -O3 -flto -std=c++17 \
  -DLIBRAW_NOTHREADS -DUSE_ZLIB -DUSE_JPEG -DNO_LCMS \
  -sUSE_ZLIB=1 -sUSE_LIBJPEG=1 \
  -I"$src" \
  "${sources[@]}" "$root/glue/virgo_libraw.cpp" \
  -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createVirgoLibRaw \
  -sENVIRONMENT=web,worker,node \
  -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=2GB \
  -sFILESYSTEM=0 \
  -sEXPORTED_FUNCTIONS=_vl_alloc,_vl_free,_vl_version,_vl_open,_vl_probe,_vl_multipliers,_vl_baseline_exposure,_vl_decode,_vl_thumb,_vl_image_free,_vl_close \
  -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAP32,HEAPF32,HEAPF64 \
  -o "$dist/virgo-libraw.mjs"

cp "$src/LICENSE.CDDL" "$src/COPYRIGHT" "$dist/"
(cd "$dist" && sha256sum virgo-libraw.mjs virgo-libraw.wasm > SHA256SUMS)
cat "$dist/SHA256SUMS"
