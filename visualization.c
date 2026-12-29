#include "cui/cui.h"
#define cui_funnel_ex cui__natural_funnel_ex
#include "upstream/src/cui_viz.c"
#undef cui_funnel_ex

// The funnel paints and hit-tests fixed-height stages. Scroll them together.
int cui_funnel_ex(cui_ctx *ui, const char *id, const cui_viz_item *stages, int count,
                  const cui_funnel_opts *opts) {
  if (!opts || !(opts->height > 0)) {
    return cui__natural_funnel_ex(ui, id, stages, count, opts);
  }
  cui_box box = {.width = opts->width.kind ? opts->width : CUI_FILL,
                 .height = CUI_PX(opts->height)};
  cui_funnel_opts inner = *opts;
  inner.width = CUI_FILL;
  cui__scroll_begin_ex(ui, cui_make_id(ui, id) ^ 0x57464eu, &box, false);
  int activated = cui__natural_funnel_ex(ui, id, stages, count, &inner);
  cui__scroll_end_ex(ui);
  ui->last_id = cui_make_id(ui, id);
  return activated;
}
