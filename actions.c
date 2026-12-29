#include "cui/cui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

bool cui_toggle_group_ex(cui_ctx *ui, const char *id, const char *const *labels,
                         int count, bool *values, const cui_toggle_group_opts *opts) {
  const cui_toggle_group_opts defaults = {0};
  if (!opts) {
    opts = &defaults;
  }
  if (!labels || !values || count <= 0) {
    return false;
  }
  int clicked = -1;
  cui_id previous = 0, target = 0;
  bool next = false;
  cui_push_id(ui, id);
  cui_box(ui, .dir = CUI_ROW, .gap = 2) {
    for (int i = 0; i < count; i++) {
      cui_push_id_int(ui, i);
      const char *icon = opts->icons ? opts->icons[i] : NULL;
      cui_button_opts button = {.variant = CUI_BUTTON_GHOST,
                                .selected = values[i],
                                .size = opts->size,
                                .icon = icon};
      bool hit;
      if (opts->icon_only && icon) {
        button.tooltip = labels[i];
        hit = cui_icon_button_ex(ui, icon, &button);
      } else {
        hit = cui_button_ex(ui, labels[i], &button);
      }
      if (hit) {
        clicked = i;
      }
      cui_id item = cui_last_id(ui);
      if (next) {
        target = item;
      }
      next = false;
      if (!cui_is_disabled(ui) && cui_focused_id(ui) == item) {
        if (cui_key_pressed(ui, CUI_KEY_LEFT)) {
          target = previous;
        } else if (cui_key_pressed(ui, CUI_KEY_RIGHT)) {
          next = true;
        }
      }
      previous = item;
      cui_pop_id(ui);
    }
  }
  cui_pop_id(ui);
  if (target) {
    cui_focus_id(ui, 0);
    cui_focus_id(ui, target);
  }
  if (clicked < 0) {
    return false;
  }
  bool changed = false;
  if (opts->exclusive) {
    for (int i = 0; i < count; i++) {
      changed |= values[i] != (i == clicked);
      values[i] = i == clicked;
    }
  } else {
    values[clicked] = !values[clicked];
    changed = true;
  }
  if (changed) {
    cui_request_redraw(ui);
  }
  return changed;
}

bool cui_confirm_button_ex(cui_ctx *ui, const char *label,
                           const cui_confirm_opts *opts) {
  const cui_confirm_opts defaults = {0};
  if (!opts) {
    opts = &defaults;
  }
  cui_push_id(ui, label);
  double *deadline = cui_state(ui, cui_make_id(ui, "deadline"), sizeof *deadline);
  double now = cui_time(ui);
  bool armed = *deadline > now && !cui_is_disabled(ui);
  if (!armed) {
    *deadline = 0;
  }
  const char *text =
      armed ? (opts->confirm_label ? opts->confirm_label : "Click to confirm") : label;
  if (!text) {
    text = "";
  }
  const char *suffix = strstr(text, "##");
  size_t length = suffix ? (size_t)(suffix - text) : strlen(text);
  /* Keep button identity (including focus) stable as the countdown changes. */
  if (length > SIZE_MAX - 64) {
    cui_pop_id(ui);
    return false;
  }
  char *caption = cui_frame_alloc(ui, length + 64);
  if (!caption) {
    cui_pop_id(ui);
    return false;
  }
  memcpy(caption, text, length);
  if (armed) {
    snprintf(caption + length, 64, " (%.0f)###confirm", ceil(*deadline - now));
  } else {
    strcpy(caption + length, "###confirm");
  }
  bool hit =
      cui_button(ui, caption, .variant = armed ? CUI_BUTTON_DANGER : opts->variant,
                 .icon = opts->icon, .size = opts->size);
  if (hit) {
    *deadline =
        armed
            ? 0
            : now + (opts->timeout > 0 && isfinite(opts->timeout) ? opts->timeout : 3);
    cui_request_redraw(ui);
  }
  if (*deadline > now) {
    double left = *deadline - now;
    cui_request_wakeup(ui, (float)(left - (ceil(left) - 1)));
  }
  cui_pop_id(ui);
  return hit && armed;
}
