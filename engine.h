#ifndef ZIRAN_CUI_ENGINE_H
#define ZIRAN_CUI_ENGINE_H

#include "cui/cui_render.h"

typedef struct {
  cui_ctx *ui;
  cui_sw_renderer *renderer;
  bool pointer_down, pointer_pressed, release_pending;
} CuiEngine;

typedef enum {
  CUI_POINTER_DOWN,
  CUI_POINTER_MOVE,
  CUI_POINTER_UP,
  CUI_POINTER_CANCEL,
  CUI_POINTER_LEAVE,
  CUI_POINTER_WHEEL
} CuiPointerAction;

typedef struct {
  CuiPointerAction action;
  bool has_position;
  float x, y;
  float scroll_x, scroll_y;
} CuiPointerEvent;

bool zx_cui_engine_init(CuiEngine *engine);
void zx_cui_engine_close(CuiEngine *engine);
void zx_cui_engine_begin(CuiEngine *engine, int width, int height, float elapsed,
                         bool dark);
void zx_cui_engine_end(CuiEngine *engine);
bool zx_cui_engine_render(CuiEngine *engine, void *rgba, int width, int height,
                          int stride);
void zx_cui_engine_pointer(CuiEngine *engine, const CuiPointerEvent *event);

#endif
