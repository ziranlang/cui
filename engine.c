#include "engine.h"
#include "upstream/src/cui_internal.h"

bool zx_cui_engine_init(CuiEngine *engine) {
  engine->renderer = cui_sw_create();
  if (!engine->renderer) {
    return false;
  }
  cui_sw_set_threads(engine->renderer, 1);
  cui_sw_set_incremental(engine->renderer, true);
  cui_ctx_desc options = {.renderer = cui_sw_iface(engine->renderer)};
  engine->ui = cui_create(&options);
  return engine->ui != NULL;
}

void zx_cui_engine_close(CuiEngine *engine) {
  if (engine->ui) {
    cui_destroy(engine->ui);
  }
  cui_sw_destroy(engine->renderer);
}

void zx_cui_engine_begin(CuiEngine *engine, int width, int height, float elapsed,
                         bool dark) {
  cui_set_viewport(engine->ui, width, height, 1);
  cui_set_theme(engine->ui, dark ? CUI_THEME_DARK : CUI_THEME_LIGHT);
  /* The first palette has no previous frame to transition from. */
  if (dark && cui_frame_count(engine->ui) == 0) {
    cui_theme *theme = cui_theme_get(engine->ui);
    float motion = theme->motion;
    theme->motion = 0;
    cui_begin_frame(engine->ui, elapsed);
    theme->motion = motion;
    return;
  }
  cui_begin_frame(engine->ui, elapsed);
}

void zx_cui_engine_end(CuiEngine *engine) {
  cui_end_frame(engine->ui);
  /* CUI normally drops capture on an idle frame. The next press may
     arrive before that frame, after this release was already consumed. */
  if (!cui_mouse_down(engine->ui, CUI_MOUSE_LEFT)) {
    engine->ui->active = 0;
    engine->ui->active_clicked = false;
  }
  engine->pointer_pressed = false;
  /* A tap can arrive between frames. Give controls which respond to a held
     pointer one draw pass before sending its release. */
  if (engine->release_pending) {
    engine->release_pending = false;
    cui_input_mouse_button(engine->ui, CUI_MOUSE_LEFT, false);
  }
}

bool zx_cui_engine_render(CuiEngine *engine, void *rgba, int width, int height,
                          int stride) {
  cui_sw_render(engine->renderer, cui_get_draw_data(engine->ui), rgba, width, height,
                stride, CUI_SW_RGBA);
  return cui_sw_last_damage(engine->renderer, NULL, NULL, NULL, NULL);
}

void zx_cui_engine_pointer(CuiEngine *engine, const CuiPointerEvent *event) {
  cui_ctx *ui = engine->ui;
  if (event->action == CUI_POINTER_CANCEL || event->action == CUI_POINTER_LEAVE) {
    cui_input_mouse_leave(ui);
  } else if (event->has_position) {
    cui_input_mouse_move(ui, event->x, event->y);
  }

  switch (event->action) {
  case CUI_POINTER_DOWN:
    if (engine->release_pending) {
      engine->release_pending = false;
      cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false);
    }
    engine->pointer_down = true;
    engine->pointer_pressed = true;
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, true);
    break;
  case CUI_POINTER_UP:
    if (engine->pointer_down) {
      engine->pointer_down = false;
      if (engine->pointer_pressed) {
        engine->release_pending = true;
      } else {
        cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false);
      }
    }
    break;
  case CUI_POINTER_CANCEL:
    engine->pointer_down = engine->pointer_pressed = engine->release_pending = false;
    cui_input_mouse_button(ui, CUI_MOUSE_LEFT, false);
    break;
  case CUI_POINTER_WHEEL:
    if (event->has_position) {
      cui_input_scroll(ui, event->scroll_x, event->scroll_y);
    }
    break;
  case CUI_POINTER_MOVE:
  case CUI_POINTER_LEAVE:
    break;
  }
}
