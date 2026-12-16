#include <zx.h>

static void zx_module_init(void) {
  zxv_type_source("import type { Element } from \"ziran\"; export interface Surface { "
                  "readonly cuiSurface: \"CuiSurface\"; }");
  zxv_export("create", zxv_native("cui.create"), "(id: string) => Surface");
  zxv_export("view", zxv_native("cui.view"),
             "( surface: Surface, draw: () => void, dark?: () => boolean ) => Element");
  zxv_export(
      "column", zxv_native("cui.column"),
      "( surface: Surface, pad: number, gap: number, draw: () => void ) => void");
  zxv_export(
      "row", zxv_native("cui.row"),
      "( surface: Surface, pad: number, gap: number, draw: () => void ) => void");
  zxv_export("heading", zxv_native("cui.heading"),
             "(surface: Surface, text: string) => void");
  zxv_export("text", zxv_native("cui.text"),
             "(surface: Surface, text: string) => void");
  zxv_export("button", zxv_native("cui.button"),
             "(surface: Surface, id: string, label: string) => boolean");
  zxv_export(
      "input", zxv_native("cui.input"),
      "( surface: Surface, id: string, placeholder: string, value: string ) => string");
  zxv_export("textarea", zxv_native("cui.textarea"),
             "( surface: Surface, id: string, placeholder: string, value: string, "
             "height?: number ) => string");
  zxv_export("slider", zxv_native("cui.slider"),
             "( surface: Surface, id: string, label: string, value: number, min: "
             "number, max: number ) => number");
  zxv_export("dialog", zxv_native("cui.dialog"),
             "( surface: Surface, title: string, open: boolean, draw: () => boolean | "
             "void ) => boolean");
  zxv_export("lineChart", zxv_native("cui.lineChart"),
             "( surface: Surface, id: string, series: string, values: number[], "
             "height: number ) => void");
}
