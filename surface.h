#ifndef ZIRAN_CUI_SURFACE_H
#define ZIRAN_CUI_SURFACE_H

#include "engine.h"
#include "zx/heap.h"

extern const char zx_cui_rgba[];

typedef struct CuiImages CuiImages;
typedef struct CuiSurface CuiSurface;

typedef struct CuiWidget CuiWidget;
typedef struct CuiChange CuiChange;

typedef enum {
  CUI_TITLE,
  CUI_LABEL,
  CUI_ACTION,
  CUI_FIELD,
  CUI_MULTILINE,
  CUI_RANGE,
  CUI_MODAL,
  CUI_PLOT
} CuiRole;

struct CuiSurface {
  CuiImages *images;
  CuiSurface *next;
  CuiEngine engine;
  unsigned char *pixels;
  char *id;
  CuiWidget *first, *last;
  CuiChange *changes;
  cui_id focused, first_control, last_control, modal;
  uint32_t semantics;
  int image, width, height;
  bool building, focus_editor, pointer_focus;
  double last_frame;
};

void zx_cui_clear_changes(CuiSurface *s);
void zx_cui_describe(CuiSurface *s, CuiRole role, const char *label);
bool zx_cui_activated(CuiSurface *s);
float zx_cui_range(CuiSurface *s, const char *label, float min, float max, float value);
char *zx_cui_edit(CuiSurface *s, const char *id, const char *value, bool multiline,
                  const char *placeholder, float height);
bool zx_cui_sync(ZxRuntime *r, CuiSurface *s);
ZxValue zx_cui_controls(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count);

CuiSurface *zx_cui_surface(ZxValue value);
cui_ctx *zx_cui_frame(const ZxValue *args, size_t count);
ZxValue zx_cui_property(ZxRuntime *r, ZxValue object, const char *name);
ZxValue zx_cui_create(ZxRuntime *, ZxValue, const ZxValue *, size_t);
ZxValue zx_cui_view(ZxRuntime *, ZxValue, const ZxValue *, size_t);

#endif
