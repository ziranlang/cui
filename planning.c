#include "cui/cui.h"
#define cui_gantt_ex cui__natural_gantt_ex
#include "upstream/src/cui_planning.c"
#undef cui_gantt_ex

// Keep the task list and horizontal timeline in one vertical viewport.
int cui_gantt_ex(cui_ctx *ui, const char *id, cui_gantt_task *tasks, int count,
                 cui_date origin, int days, const cui_gantt_opts *opts) {
  if (!opts || !opts->height.kind) {
    return cui__natural_gantt_ex(ui, id, tasks, count, origin, days, opts);
  }
  cui_box box = {.width = CUI_FILL, .height = opts->height};
  cui__scroll_begin_ex(ui, cui_make_id(ui, id) ^ 0x574754u, &box, false);
  int activated = cui__natural_gantt_ex(ui, id, tasks, count, origin, days, opts);
  cui__scroll_end_ex(ui);
  ui->last_id = cui_make_id(ui, id);
  return activated;
}
