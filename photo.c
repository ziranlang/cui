#include "cui/cui.h"
#define cui_cropper_ex cui__inset_cropper_ex
#include "upstream/src/cui_photo.c"
#undef cui_cropper_ex

// A new crop covers the largest centered rectangle at the requested ratio.
// Preserve an existing selection when the user returns to the editor.
bool cui_cropper_ex(cui_ctx *ui, const char *id, cui_texture tex, int image_w,
                    int image_h, cui_rect *crop, const cui_cropper_opts *opts) {
  cui_rect local = {0};
  if (!crop) {
    crop = &local;
  }
  if ((crop->w <= 0 || crop->h <= 0) && image_w > 0 && image_h > 0) {
    float aspect = opts ? (opts->round ? 1 : opts->aspect) : 0;
    float w = image_w, h = image_h;
    if (aspect > 0) {
      if (w > h * aspect) {
        w = h * aspect;
      } else {
        h = w / aspect;
      }
    }
    *crop = (cui_rect){(image_w - w) * .5f, (image_h - h) * .5f, w, h};
  }
  return cui__inset_cropper_ex(ui, id, tex, image_w, image_h, crop, opts);
}
