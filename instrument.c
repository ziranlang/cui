#include "cui/cui.h"
#define cui_dot_chart_ex cui__stack_chart_ex
#include "upstream/src/cui_instrument.c"
#undef cui_dot_chart_ex

// Keep the total at the cursor and show the named bands on the far side.
static void paint_series(cui_ctx *ui, cui_node *node, void *data) {
  cui__paint_dot_chart(ui, node, data);
  const cui__dm_paint *p = data;
  cui_rect plot = cui__dm_plot(node->rect, p->head, p->axis_on);
  float size = cui__fs(ui, ui->theme.text_xs);
  float line = cui__font_line_height(ui, CUI_FONT_MONO, size);
  float y = plot.y, limit = plot.w / 2 - 12;
  if (limit <= 0) {
    return;
  }
  for (int k = 0; k < p->ns && y + line <= plot.y + plot.h; k++) {
    if (!p->names[k]) {
      continue;
    }
    double v = cui__dm_at(p->vals[k], p->n, p->cursor);
    const char *value =
        p->value_label ? cui__ins_call(ui, p->value_label, p->value_user, v)
                       : cui__frame_printf(ui, p->fmt && *p->fmt ? p->fmt : "%.0f", v);
    const char *text =
        cui__frame_printf(ui, "%s %s%s%s", p->names[k], value,
                          p->unit && *p->unit ? " " : "", p->unit ? p->unit : "");
    float width = cui__text_width(ui, CUI_FONT_MONO, size, text, -1, true);
    width = CUI_MIN(width, limit);
    float x = plot.x + (p->cursor <= (p->n - 1) / 2 ? plot.w - width - 6 : 0);
    cui_draw_rect(ui, (cui_rect){x, y, width + 6, line}, CUI_CORNERS(3),
                  cui_alpha(CUI_C(ui, BACKGROUND), 0.9f));
    cui__draw_text_ellipsis(ui, CUI_FONT_MONO, size, x + 3, y, limit,
                            CUI_C(ui, FOREGROUND), text, -1, true);
    y += line;
  }
}

cui_dot_chart_result cui_dot_chart_ex(cui_ctx *ui, const char *id,
                                      const cui_dot_series *series, int nseries,
                                      int count, const cui_dot_chart_opts *opts) {
  cui_dot_chart_result result =
      cui__stack_chart_ex(ui, id, series, nseries, count, opts);
  if (result.hovered < 0 || nseries < 2 || (opts && opts->no_readout)) {
    return result;
  }
  // The pinned chart owns the last node. Its paint record reserves the names
  // array, but does not populate it before deferred rendering.
  cui_node *node = &ui->nodes[ui->node_count - 1];
  cui__dm_paint *p = node->paint_data;
  for (int k = 0; k < p->ns; k++) {
    const char *name = series[k].name;
    if (!name || !*name) {
      continue;
    }
    if (!p->names) {
      p->names = cui__frame_alloc(ui, sizeof(*p->names) * p->ns);
      memset(p->names, 0, sizeof(*p->names) * p->ns);
      node->paint = paint_series;
    }
    p->names[k] = cui__frame_strdup(ui, name, -1);
  }
  return result;
}
