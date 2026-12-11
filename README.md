# virgo-libraw-wasm

[LibRaw](https://www.libraw.org) 0.22.3 compiled to WebAssembly, used by Virgo's Studio Photo to decode camera RAW files in a browser Worker and on the server.

## Licences

- **LibRaw** is dual-licensed (LGPL-2.1 or CDDL-1.0). This build is distributed under the **CDDL-1.0** option: see [`LICENSE`](LICENSE) (the CDDL text from the LibRaw sources) and [`COPYRIGHT.LibRaw`](COPYRIGHT.LibRaw). Every release ships `LICENSE.CDDL` and `COPYRIGHT` taken unchanged from the LibRaw tarball.
- The build script, the C glue in `glue/` and the CI workflow are **MIT** ([`LICENSE-MIT`](LICENSE-MIT)).
- No GPL code is included: LibRaw's optional GPL demosaic packs are not part of its sources and are not enabled. zlib and libjpeg come from Emscripten's ports (zlib and IJG licences).
- This repository holds no Virgo application code.

## What it builds

`dist/virgo-libraw.mjs` (Emscripten ES module loader, `createVirgoLibRaw`) and `dist/virgo-libraw.wasm`, plus `SHA256SUMS`. The C API (`glue/virgo_libraw.cpp`):

| Function | Purpose |
| --- | --- |
| `vl_open(data, size, *error)` | open a RAW file from memory |
| `vl_probe(raw, *probe)` | sensor size, orientation, ISO, aperture, shutter, focal length, capture time, make, model, lens |
| `vl_multipliers(raw, *rgb)` | as-shot white balance multipliers, green = 1 |
| `vl_baseline_exposure(raw)` | the DNG BaselineExposure in EV, or -999 when the file records none |
| `vl_decode(raw, half_size, *error)` | linear 16-bit RGB, Rec.2020 primaries, as-shot white balance, no auto brightness, no flip |
| `vl_thumb(raw, *error)` | the embedded preview |
| `vl_image_free`, `vl_close`, `vl_alloc`, `vl_free`, `vl_version` | memory and lifetime |

## Reproducing a build

```sh
docker run --rm -v "$PWD:/src" -w /src emscripten/emsdk:7.0.5 ./build.sh
```

`build.sh` downloads the pinned LibRaw tarball, checks its sha256, compiles with fixed flags and `SOURCE_DATE_EPOCH=0`, and prints the sha256 of the outputs. CI runs the same command; a tag `v*` publishes a release with the outputs and their checksums.

## Replacing the decoder

The module is loaded at runtime as a separate file. To use your own build, compile this repository (or a modified LibRaw) with the same exported functions and point Virgo's decoder at the new `virgo-libraw.mjs` and `virgo-libraw.wasm`.
