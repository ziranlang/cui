#include "surface.h"
#include "selection.h"
#include "upstream/src/cui_internal.h"
#include "zx/ui/builder.h"
#include "numeric_text.h"

/* CUI owns the frame arena. Only stable IDs cross the frame boundary in event
   closures. In particular, labels have no CUI ID, and their node indices are
   valid only until the next begin_frame. */
struct CuiWidget {
  CuiWidget *next;
  CuiRole role;
  cui_id id, layer, range_id;
  int node;
  const char *label, *text;
  float min, max, value;
  cui_rect rect;
};

/* Hosts can send several edits between draws, including edits to different
   fields. Keep the latest complete value and selection for each control. */
struct CuiChange {
  CuiChange *next;
  cui_id id;
  char *text;
  int anchor, caret;
  bool activated;
};

static CuiChange *change(CuiSurface *s, cui_id id, bool create) {
  for (CuiChange *c = s->changes; c; c = c->next) {
    if (c->id == id) {
      return c;
    }
  }
  if (!create) {
    return NULL;
  }
  CuiChange *c = calloc(1, sizeof *c);
  if (!c) {
    zx_error("cannot allocate CUI event");
  }
  c->id = id;
  c->anchor = c->caret = -1;
  c->next = s->changes;
  s->changes = c;
  return c;
}

void zx_cui_clear_changes(CuiSurface *s) {
  while (s->changes) {
    CuiChange *c = s->changes;
    s->changes = c->next;
    free(c->text);
    free(c);
  }
}

void zx_cui_describe(CuiSurface *s, CuiRole role, const char *label) {
  cui_ctx *ui = s->engine.ui;
  CuiWidget *w = cui_frame_alloc(ui, sizeof *w);
  w->role = role;
  w->layer = ui->current_layer;
  w->node = role == CUI_MODAL ? cui__current(ui) : ui->last_node;
  if (role != CUI_TITLE && role != CUI_LABEL && role != CUI_MODAL) {
    w->id = cui_last_id(ui);
  }
  bool display =
      role == CUI_ACTION || role == CUI_LABEL || role == CUI_MODAL || role == CUI_RANGE;
  w->label = cui__frame_strdup(ui, label, display ? cui__display_len(label) : -1);
  if (s->last) {
    s->last->next = w;
  } else {
    s->first = w;
  }
  s->last = w;
}

bool zx_cui_activated(CuiSurface *s) {
  CuiChange *c = change(s, s->last->id, false);
  return c && c->activated;
}

static float range_value(float value, float min, float max, CuiChange *c) {
  if (!c || !c->text) {
    return value;
  }
  return fminf(max, fmaxf(min, strtof(c->text, NULL)));
}

float zx_cui_range(CuiSurface *s, const char *label, float min, float max,
                   float value) {
  cui_ctx *ui = s->engine.ui;
  /* The focus target is the track. Route host edits by the slider's own
     scoped ID so they can be applied before the track is laid out. */
  cui_id id = cui_make_id(ui, label);
  value = range_value(value, min, max, change(s, id, false));
  cui_slider_ex(ui, label, &value, min, max, &(cui_slider_opts){.width = CUI_FILL});
  zx_cui_describe(s, CUI_RANGE, label);
  CuiWidget *w = s->last;
  w->range_id = id;
  w->min = min;
  w->max = max;
  w->value = value;
  return value;
}

static int caret_position(const char *text, int bytes) {
  int units = 0;
  for (int i = 0; i < bytes && text[i]; i++) {
    unsigned char ch = text[i];
    if ((ch & 0xc0) != 0x80) {
      units += ch >= 0xf0 ? 2 : 1;
    }
  }
  return units;
}

char *zx_cui_edit(CuiSurface *s, const char *id, const char *value, bool multiline,
                  const char *placeholder, float height) {
  cui_ctx *ui = s->engine.ui;
  cui_id key = cui_make_id(ui, id);
  CuiChange *c = change(s, key, false);
  const char *content = c && c->text ? c->text : value;
  char *buffer = cui_frame_strdup(ui, content);
  int size = (int)strlen(buffer);
  if (c) {
    cui_edit_state *edit = cui_state(ui, key, sizeof *edit);
    edit->cursor = c->caret < 0 ? size : zx_cui_byte_offset(buffer, size, c->caret);
    edit->anchor = c->anchor < 0 || c->anchor == c->caret
                       ? edit->cursor
                       : zx_cui_byte_offset(buffer, size, c->anchor);
    ui->caret_time = ui->time;
  }
  cui_input_opts opts = {.placeholder = cui_frame_strdup(ui, placeholder),
                         .width = CUI_FILL,
                         .height = height};
  /* Text, IME commits and clipboard edits arrive as complete host values.
     CUI handles pointer placement, wrapping, scrolling and painting. */
  size_t capacity = (size_t)size + 1;
  if (multiline) {
    cui_textarea_ex(ui, id, buffer, capacity, &opts);
  } else {
    cui_input_ex(ui, id, buffer, capacity, &opts);
  }
  zx_cui_describe(s, multiline ? CUI_MULTILINE : CUI_FIELD,
                  *placeholder ? placeholder : id);
  s->last->text = buffer;
  return buffer;
}

static void element_id(char id[256], CuiSurface *s, cui_id key) {
  snprintf(id, 256, "%s-cui-%08x", s->id, (unsigned)key);
}

bool zx_cui_sync(ZxRuntime *r, CuiSurface *s) {
  cui_ctx *ui = s->engine.ui;
  cui_id focus = cui_focused_id(ui);
  uint32_t hash = ui->modal.id;
  bool requested = false;
  s->first_control = s->last_control = 0;
  s->focus_editor = false;
  for (CuiWidget *w = s->first; w; w = w->next) {
    if (w->layer != ui->modal.id) {
      continue;
    }
    w->rect = w->id ? cui_get_rect(ui, w->id) : ui->nodes[w->node].rect;
    /* The pixel renderer may report no damage for a semantic-only change. */
    hash = cui__hash_str(w->label, hash ^ w->id ^ (unsigned)w->role);
    hash = cui__hash(&w->rect, sizeof w->rect, hash);
    if (w->text) {
      hash = cui__hash_str(w->text, hash);
    } else if (w->role == CUI_RANGE) {
      float range[] = {w->min, w->max, w->value};
      hash = cui__hash(range, sizeof range, hash);
    }
    if (w->id && w->role != CUI_PLOT) {
      if (!s->first_control) {
        s->first_control = w->id;
      }
      s->last_control = w->id;
    }
    if (focus && w->id == focus) {
      s->focus_editor = w->text != NULL;
      if (r->focus && (focus != s->focused || s->pointer_focus)) {
        char id[256];
        element_id(id, s, focus);
        bool place = w->text && ui->edit && s->pointer_focus;
        r->focus(r, id, place ? caret_position(w->text, ui->edit->cursor) : 0, place);
        requested = true;
      }
    }
  }
  if (ui->modal.id && ui->modal.id != s->modal && s->first_control) {
    cui_focus_id(ui, s->first_control);
  }
  s->modal = ui->modal.id;
  s->pointer_focus = false;
  s->focused = focus;
  bool changed = hash != s->semantics;
  s->semantics = hash;
  return changed || requested;
}

typedef enum { FOCUS, BLUR, CLICK, INPUT, SELECT } Event;

static ZxValue event(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  CuiSurface *s = zx_cui_surface(self.heap->items[0]);
  cui_id id = (cui_id)self.heap->items[1].number;
  Event kind = (Event)self.heap->items[2].number;
  cui_ctx *ui = s->engine.ui;
  if (kind == FOCUS || kind == CLICK) {
    if (id != cui_focused_id(ui)) {
      cui_focus_id(ui, id);
      ui->focus_visible = true;
    }
    if (kind == CLICK) {
      change(s, id, true)->activated = true;
    }
  } else if (kind == BLUR) {
    /* Removing the opener blurs it before CUI applies the dialog's queued
       focus on the next frame. Clearing focus here would cancel that request. */
    if (id == cui_focused_id(ui) && !s->pointer_focus && !ui->focus_next_request) {
      cui_focus_id(ui, 0);
    }
  } else if (kind == INPUT && count) {
    CuiChange *c = change(s, id, true);
    free(c->text);
    c->text = zx_to_utf8(r, args[0]);
    c->caret = c->anchor = -1;
  } else if (kind == SELECT && count) {
    CuiChange *c = change(s, id, true);
    c->anchor = (int)zx_cui_property(r, args[0], "anchor").number;
    c->caret = (int)zx_cui_property(r, args[0], "caret").number;
  }
  return zx_boolean(1);
}

static ZxValue handler(ZxRuntime *r, ZxValue surface, cui_id id, Event kind) {
  ZxValue captures[] = {surface, zx_number(id), zx_number(kind)};
  return zx_native_closure(r, event, captures, 3);
}

static ZxValue control(ZxRuntime *r, ZxValue surface, CuiSurface *s, CuiWidget *w) {
  char style[256], id[256];
  cui_rect box = w->rect;
  NumericLocale locale = numeric_locale_enter();
  snprintf(
      style, sizeof style,
      "position:absolute;left:%.2fpx;top:%.2fpx;width:%.2fpx;height:%.2fpx;"
      "margin:0;box-sizing:border-box;opacity:0;pointer-events:none;overflow:hidden",
      box.x, box.y, box.w, box.h);
  numeric_locale_leave(locale);
  const char *tag = "span";
  ZxValue label = zx_utf8(r, w->label);
  ZxUiProperty props[14] = {{"style", zx_utf8(r, style)}};
  size_t n = 1;
  if (w->role == CUI_TITLE || w->role == CUI_LABEL) {
    return zx_ui_element(r, w->role == CUI_TITLE ? "h1" : "span", props, n, &label, 1);
  }
  props[n++] = (ZxUiProperty){"aria-label", label};
  if (w->role == CUI_PLOT) {
    props[n++] = (ZxUiProperty){"role", zx_utf8(r, "img")};
  } else {
    element_id(id, s, w->id);
    props[n++] = (ZxUiProperty){"id", zx_utf8(r, id)};
    props[n++] = (ZxUiProperty){"onFocus", handler(r, surface, w->id, FOCUS)};
    props[n++] = (ZxUiProperty){"onBlur", handler(r, surface, w->id, BLUR)};
    if (w->role == CUI_ACTION) {
      tag = "button";
      props[n++] = (ZxUiProperty){"type", zx_utf8(r, "button")};
      props[n++] = (ZxUiProperty){"onClick", handler(r, surface, w->id, CLICK)};
    } else {
      tag = w->role == CUI_MULTILINE ? "textarea" : "input";
      cui_id input_id = w->role == CUI_RANGE ? w->range_id : w->id;
      CuiChange *c = change(s, input_id, false);
      props[n++] = (ZxUiProperty){"onInput", handler(r, surface, input_id, INPUT)};
      if (w->role == CUI_RANGE) {
        props[n++] = (ZxUiProperty){"type", zx_utf8(r, "range")};
        props[n++] = (ZxUiProperty){"min", zx_number(w->min)};
        props[n++] = (ZxUiProperty){"max", zx_number(w->max)};
        props[n++] = (ZxUiProperty){"step", zx_utf8(r, "any")};
        props[n++] = (ZxUiProperty){
            "value", zx_number(range_value(w->value, w->min, w->max, c))};
      } else {
        props[n++] =
            (ZxUiProperty){"value", zx_utf8(r, c && c->text ? c->text : w->text)};
        props[n++] =
            (ZxUiProperty){"onSelectionChange", handler(r, surface, w->id, SELECT)};
      }
    }
  }
  return zx_ui_element(r, tag, props, n, NULL, 0);
}

ZxValue zx_cui_controls(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)args;
  (void)count;
  ZxValue surface = self.heap->items[0];
  CuiSurface *s = zx_cui_surface(surface);
  cui_id modal = s->engine.ui->modal.id;
  const char *title = NULL;
  size_t size = 0;
  for (CuiWidget *w = s->first; w; w = w->next) {
    if (w->layer == modal) {
      if (w->role == CUI_MODAL) {
        title = w->label;
      } else {
        size++;
      }
    }
  }
  if (!size) {
    return zx_void();
  }
  ZxValue *items = malloc(size * sizeof *items);
  if (!items) {
    zx_error("cannot allocate CUI controls");
  }
  size_t i = 0;
  for (CuiWidget *w = s->first; w; w = w->next) {
    if (w->layer == modal && w->role != CUI_MODAL) {
      items[i++] = control(r, surface, s, w);
    }
  }
  ZxValue result;
  if (title) {
    ZxUiProperty props[] = {
        {"role", zx_utf8(r, "dialog")},
        {"aria-modal", zx_boolean(1)},
        {"aria-label", zx_utf8(r, title)},
        {"style", zx_utf8(r, "position:absolute;inset:0;pointer-events:none")}};
    result = zx_ui_element(r, "div", props, 4, items, size);
  } else {
    result = zx_array(r, items, size);
  }
  free(items);
  return result;
}
