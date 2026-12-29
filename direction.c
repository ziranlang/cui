#include "upstream/src/cui_internal.h"
#include "upstream/src/cui_bidi.h"

#ifdef CUI_TEXT_SHAPING
#include "upstream/src/cui_layout.c"
#else
#define cui__layout cui_layout_resolved
#include "upstream/src/cui_layout.c"
#undef cui__layout

/* The pinned layout only inspects AUTO nodes with shaping enabled. Use the
   same first-strong rule in the portable build, before layout measures text.
   Nested direction scopes and icon glyphs do not determine a parent's flow. */
static cui_direction first_strong(cui_ctx *ui, const cui_node *node) {
  if ((node->flags & CUI_NF_TEXT) && node->font != CUI_FONT_ICONS) {
    for (int i = 0; i < node->text_len;) {
      uint32_t cp;
      i += cui__utf8_decode(node->text + i, node->text_len - i, &cp);
      int dir = cui__bidi_strong_direction(cp);
      if (dir >= 0) {
        return dir ? CUI_DIRECTION_RTL : CUI_DIRECTION_LTR;
      }
    }
  }
  for (int i = node->first; i >= 0; i = ui->nodes[i].next) {
    if (ui->nodes[i].direction != CUI_DIRECTION_INHERIT) {
      continue;
    }
    cui_direction dir = first_strong(ui, &ui->nodes[i]);
    if (dir != CUI_DIRECTION_INHERIT) {
      return dir;
    }
  }
  return CUI_DIRECTION_INHERIT;
}

void cui__layout(cui_ctx *ui) {
  for (int i = 0; i < ui->node_count; i++) {
    cui_node *node = &ui->nodes[i];
    if (node->direction == CUI_DIRECTION_AUTO) {
      node->direction = first_strong(ui, node);
    }
  }
  cui_layout_resolved(ui);
}
#endif
