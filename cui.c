#include <zx.h>

static void zx_module_init(void) {
  /* The native handles are opaque to the compiler. Describe the public calls
     here so the image, editor bindings and reference pages share one contract. */
  zxv_type_source(
      "export interface Surface { readonly cuiSurface: \"CuiSurface\"; }\n"
      "export declare function create(id: string): Surface;\n"
      "export declare function view(surface: Surface, draw: () => void, "
      "dark?: () => boolean): Element;\n"
      "export declare function column(surface: Surface, pad: number, gap: number, "
      "draw: () => void): void;\n"
      "export declare function row(surface: Surface, pad: number, gap: number, "
      "draw: () => void): void;\n"
      "export declare function heading(surface: Surface, text: string): void;\n"
      "export declare function text(surface: Surface, text: string): void;\n"
      "export declare function button(surface: Surface, id: string, label: string): "
      "boolean;\n"
      "export declare function input(surface: Surface, id: string, placeholder: "
      "string, "
      "value: string): string;\n"
      "export declare function textarea(surface: Surface, id: string, placeholder: "
      "string, "
      "value: string, height?: number): string;\n"
      "export declare function slider(surface: Surface, id: string, label: string, "
      "value: number, min: number, max: number): number;\n"
      "export declare function dialog(surface: Surface, title: string, open: boolean, "
      "draw: () => boolean | void): boolean;\n"
      "export declare function lineChart(surface: Surface, id: string, series: string, "
      "values: number[], height: number): void;\n");
  zxv_export("create", zxv_native("cui.create"));
  zxv_export("view", zxv_native("cui.view"));
  zxv_export("column", zxv_native("cui.column"));
  zxv_export("row", zxv_native("cui.row"));
  zxv_export("heading", zxv_native("cui.heading"));
  zxv_export("text", zxv_native("cui.text"));
  zxv_export("button", zxv_native("cui.button"));
  zxv_export("input", zxv_native("cui.input"));
  zxv_export("textarea", zxv_native("cui.textarea"));
  zxv_export("slider", zxv_native("cui.slider"));
  zxv_export("dialog", zxv_native("cui.dialog"));
  zxv_export("lineChart", zxv_native("cui.lineChart"));
}
