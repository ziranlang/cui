#include <zx.h>

static void zx_module_init(void) {
  zxv_export("create", zxv_native("cui.create"));
  zxv_export("view", zxv_native("cui.view"));
  zxv_export(
      "column", zxv_native("cui.column"));
  zxv_export(
      "row", zxv_native("cui.row"));
  zxv_export("heading", zxv_native("cui.heading"));
  zxv_export("text", zxv_native("cui.text"));
  zxv_export("button", zxv_native("cui.button"));
  zxv_export(
      "input", zxv_native("cui.input"));
  zxv_export("textarea", zxv_native("cui.textarea"));
  zxv_export("slider", zxv_native("cui.slider"));
  zxv_export("dialog", zxv_native("cui.dialog"));
  zxv_export("lineChart", zxv_native("cui.lineChart"));
}
