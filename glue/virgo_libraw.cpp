// SPDX-License-Identifier: MIT
// Thin C API over LibRaw for WebAssembly callers. Part of the build scripts, not of LibRaw.
#include <cstdlib>
#include <cstring>
#include <emscripten/emscripten.h>

#include "libraw/libraw.h"

extern "C" {

struct VlProbe {
  double width;
  double height;
  double flip;
  double iso;
  double aperture;
  double shutter;
  double focal;
  double timestamp;
  double thumbs;
  char make[64];
  char model[64];
  char lens[128];
};

EMSCRIPTEN_KEEPALIVE void *vl_alloc(size_t size) { return malloc(size); }

EMSCRIPTEN_KEEPALIVE void vl_free(void *pointer) { free(pointer); }

EMSCRIPTEN_KEEPALIVE int vl_version(void) { return LIBRAW_VERSION; }

EMSCRIPTEN_KEEPALIVE LibRaw *vl_open(const void *data, size_t size, int *error) {
  LibRaw *raw = new LibRaw(LIBRAW_OPTIONS_NONE);
  *error = raw->open_buffer(data, size);
  if (*error != LIBRAW_SUCCESS) {
    delete raw;
    return nullptr;
  }
  return raw;
}

EMSCRIPTEN_KEEPALIVE void vl_probe(LibRaw *raw, VlProbe *out) {
  const libraw_data_t &d = raw->imgdata;
  memset(out, 0, sizeof(VlProbe));
  out->width = d.sizes.width;
  out->height = d.sizes.height;
  out->flip = d.sizes.flip;
  out->iso = d.other.iso_speed;
  out->aperture = d.other.aperture;
  out->shutter = d.other.shutter;
  out->focal = d.other.focal_len;
  out->timestamp = static_cast<double>(d.other.timestamp);
  out->thumbs = d.thumbs_list.thumbcount;
  strncpy(out->make, d.idata.make, sizeof(out->make) - 1);
  strncpy(out->model, d.idata.model, sizeof(out->model) - 1);
  strncpy(out->lens, d.lens.Lens, sizeof(out->lens) - 1);
}

// Writes the as-shot multipliers (R, G, B) normalized to green.
EMSCRIPTEN_KEEPALIVE void vl_multipliers(LibRaw *raw, float *out) {
  const float *mul = raw->imgdata.color.cam_mul;
  const float green = mul[1] > 0 ? mul[1] : 1.0f;
  out[0] = mul[0] / green;
  out[1] = 1.0f;
  out[2] = mul[2] / green;
}

// The DNG BaselineExposure in EV, or -999 when the file records none (non-DNG raws).
EMSCRIPTEN_KEEPALIVE float vl_baseline_exposure(LibRaw *raw) {
  return raw->imgdata.color.dng_levels.baseline_exposure;
}

// Linear 16-bit RGB in Rec.2020 primaries, as-shot white balance, no auto brightness, no flip.
EMSCRIPTEN_KEEPALIVE libraw_processed_image_t *vl_decode(LibRaw *raw, int half_size, int *error) {
  libraw_output_params_t &p = raw->imgdata.params;
  p.output_color = 8;
  p.gamm[0] = 1.0;
  p.gamm[1] = 1.0;
  p.no_auto_bright = 1;
  p.output_bps = 16;
  p.use_camera_wb = 1;
  p.use_camera_matrix = 1;
  p.half_size = half_size;
  p.user_flip = 0;
  p.highlight = 0;
  *error = raw->unpack();
  if (*error != LIBRAW_SUCCESS) return nullptr;
  *error = raw->dcraw_process();
  if (*error != LIBRAW_SUCCESS) return nullptr;
  return raw->dcraw_make_mem_image(error);
}

EMSCRIPTEN_KEEPALIVE libraw_processed_image_t *vl_thumb(LibRaw *raw, int *error) {
  *error = raw->unpack_thumb();
  if (*error != LIBRAW_SUCCESS) return nullptr;
  return raw->dcraw_make_mem_thumb(error);
}

EMSCRIPTEN_KEEPALIVE void vl_image_free(libraw_processed_image_t *image) {
  LibRaw::dcraw_clear_mem(image);
}

EMSCRIPTEN_KEEPALIVE void vl_close(LibRaw *raw) {
  raw->recycle();
  delete raw;
}
}
