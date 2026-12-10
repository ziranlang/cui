#include "surface.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define NATIVE(name)                                                                   \
  static ZxValue name(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count)

static float number(const ZxValue *args, size_t count, size_t i, const char *name) {
  double value = zx_check_number(args, count, i, name);
  if (!isfinite(value) || fabs(value) > 1e12) {
    zx_error("%s expects a finite number in the supported range", name);
  }
  return (float)value;
}

static ZxValue check_draw(const ZxValue *args, size_t count, size_t i) {
  if (i >= count || args[i].type != ZX_FUNCTION) {
    zx_error("CUI layout requires a draw callback");
  }
  return args[i];
}

static ZxValue box(ZxRuntime *r, const ZxValue *args, size_t count, bool horizontal) {
  cui_ctx *ui = zx_cui_frame(args, count);
  float pad = number(args, count, 1, "CUI padding");
  float gap = number(args, count, 2, "CUI gap");
  ZxValue draw = check_draw(args, count, 3);
  cui_box opts = {.dir = horizontal ? CUI_ROW : CUI_COLUMN,
                  .width = CUI_FILL,
                  .pad = fmaxf(0, pad),
                  .gap = fmaxf(0, gap),
                  .wrap = horizontal};
  cui_box_begin(ui, &opts);
  ZxValue result;
  int ok = zx_protected_call(r, draw, NULL, 0, &result);
  cui_box_end(ui);
  if (!ok) {
    zx_throw(r, result);
  }
  return zx_void();
}

NATIVE(column) {
  (void)self;
  return box(r, args, count, false);
}

NATIVE(row) {
  (void)self;
  return box(r, args, count, true);
}

NATIVE(heading) {
  (void)self;
  cui_ctx *ui = zx_cui_frame(args, count);
  char *text = zx_check_string(r, args, count, 1, NULL, "cui.heading");
  cui_heading(ui, text, 1);
  free(text);
  return zx_void();
}

NATIVE(text) {
  (void)self;
  cui_ctx *ui = zx_cui_frame(args, count);
  char *label = zx_check_string(r, args, count, 1, NULL, "cui.text");
  cui_label(ui, label);
  free(label);
  return zx_void();
}

NATIVE(button) {
  (void)self;
  cui_ctx *ui = zx_cui_frame(args, count);
  char *id = zx_check_string(r, args, count, 1, NULL, "cui.button ID");
  char *label = zx_check_string(r, args, count, 2, NULL, "cui.button label");
  cui_push_id(ui, id);
  bool clicked =
      cui_button_ex(ui, label, &(cui_button_opts){.variant = CUI_BUTTON_PRIMARY});
  cui_pop_id(ui);
  free(label);
  free(id);
  return zx_boolean(clicked);
}

NATIVE(slider) {
  (void)self;
  cui_ctx *ui = zx_cui_frame(args, count);
  float value = number(args, count, 3, "cui.slider value");
  float min = number(args, count, 4, "cui.slider minimum");
  float max = number(args, count, 5, "cui.slider maximum");
  if (max <= min) {
    zx_error("cui.slider maximum must be greater than its minimum");
  }
  char *id = zx_check_string(r, args, count, 1, NULL, "cui.slider ID");
  char *label = zx_check_string(r, args, count, 2, NULL, "cui.slider label");
  value = fminf(max, fmaxf(min, value));
  cui_push_id(ui, id);
  cui_slider_ex(ui, label, &value, min, max, &(cui_slider_opts){.width = CUI_FILL});
  cui_pop_id(ui);
  free(label);
  free(id);
  return zx_number(value);
}

NATIVE(input) {
  (void)self;
  cui_ctx *ui = zx_cui_frame(args, count);
  char *value = zx_check_string(r, args, count, 3, NULL, "cui.input value");
  char buffer[4096];
  size_t bytes = strlen(value) + 1;
  if (bytes > sizeof buffer) {
    free(value);
    zx_error("cui.input supports up to 4095 UTF-8 bytes");
  }
  memcpy(buffer, value, bytes);
  free(value);
  char *id = zx_check_string(r, args, count, 1, NULL, "cui.input ID");
  char *placeholder = zx_check_string(r, args, count, 2, NULL, "cui.input placeholder");
  cui_input_ex(ui, id, buffer, sizeof buffer,
               &(cui_input_opts){.placeholder = cui_frame_strdup(ui, placeholder),
                                 .width = CUI_FILL});
  free(placeholder);
  free(id);
  return zx_utf8(r, buffer);
}

NATIVE(dialog) {
  (void)self;
  CuiSurface *s = zx_cui_surface(count ? args[0] : zx_void());
  cui_ctx *ui = zx_cui_frame(args, count);
  ZxValue draw = check_draw(args, count, 3);
  bool open = zx_truth(args[2]);
  char *title = zx_check_string(r, args, count, 1, NULL, "cui.dialog title");
  bool visible = cui_dialog_begin(
      ui, title, &open, &(cui_dialog_opts){.width = fminf(440, s->width - 24)});
  free(title);
  if (visible) {
    ZxValue result;
    int ok = zx_protected_call(r, draw, NULL, 0, &result);
    cui_dialog_end(ui);
    if (!ok) {
      zx_throw(r, result);
    }
    if (result.type == ZX_BOOLEAN && !result.number) {
      open = false;
    }
  }
  return zx_boolean(open);
}

NATIVE(line_chart) {
  (void)self;
  cui_ctx *ui = zx_cui_frame(args, count);
  float height = number(args, count, 4, "cui.lineChart height");
  ZxValue series_data = args[3];
  size_t length;
  if (series_data.type == ZX_ARRAY) {
    length = series_data.heap->length;
  } else if (series_data.type == ZX_TABLE) {
    length = zx_table_length(series_data);
  } else {
    zx_error("cui.lineChart requires a series of numbers");
  }
  if (length > 1024 || height <= 0) {
    zx_error("cui.lineChart requires up to 1024 values and a positive height");
  }
  float values[1024];
  for (size_t i = 0; i < length; i++) {
    ZxValue item = series_data.type == ZX_ARRAY
                       ? series_data.heap->items[i]
                       : zx_table_get(series_data, zx_number((double)i + 1));
    values[i] = number(&item, 1, 0, "cui.lineChart value");
  }
  char *id = zx_check_string(r, args, count, 1, NULL, "cui.lineChart ID");
  char *name = zx_check_string(r, args, count, 2, NULL, "cui.lineChart series name");
  cui_series series = {.name = name, .values = values, .count = (int)length};
  cui_line_chart_ex(ui, id, &series, 1,
                    &(cui_chart_opts){.area = true, .height = height});
  free(name);
  free(id);
  return zx_void();
}

void zx_cui_register(ZxRuntime *r, void *platform) {
  (void)platform;

  const struct {
    const char *name;
    ZxNative function;
  } bindings[] = {
      {"cui.create", zx_cui_create}, {"cui.view", zx_cui_view},
      {"cui.column", column},        {"cui.row", row},
      {"cui.heading", heading},      {"cui.text", text},
      {"cui.button", button},        {"cui.slider", slider},
      {"cui.input", input},          {"cui.dialog", dialog},
      {"cui.lineChart", line_chart},
  };

  for (size_t i = 0; i < sizeof bindings / sizeof *bindings; i++) {
    zx_register_native(r, bindings[i].name, bindings[i].function);
  }
}
