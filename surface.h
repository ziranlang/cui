#ifndef ZIRAN_CUI_SURFACE_H
#define ZIRAN_CUI_SURFACE_H

#include "engine.h"
#include "zx/heap.h"

extern const char zx_cui_rgba[];

typedef struct CuiImages CuiImages;
typedef struct CuiSurface CuiSurface;

struct CuiSurface {
  CuiImages *images;
  CuiSurface *next;
  CuiEngine engine;
  unsigned char *pixels;
  char *id, *editor;
  int image, width, height;
  bool building, focus_editor;
  double last_frame;
};

CuiSurface *zx_cui_surface(ZxValue value);
cui_ctx *zx_cui_frame(const ZxValue *args, size_t count);
ZxValue zx_cui_property(ZxRuntime *r, ZxValue object, const char *name);
ZxValue zx_cui_create(ZxRuntime *, ZxValue, const ZxValue *, size_t);
ZxValue zx_cui_view(ZxRuntime *, ZxValue, const ZxValue *, size_t);

#endif
