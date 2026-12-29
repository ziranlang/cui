#include "cui/cui.h"
#include "upstream/src/cui_internal.h"

/* A stable trigger ID keeps keyboard focus when the displayed value changes. */
static bool trigger(cui_ctx *ui, const char *label, const char *value, cui_size width,
                    const char *icon) {
  if (label) {
    cui_label(ui, label);
  }
  if (cui_button(ui, cui__frame_printf(ui, "%s###value", value), .icon = icon,
                 .width = width.kind ? width : CUI_FILL)) {
    cui_popover_toggle(ui, "panel");
    return cui_popover_is_open(ui, "panel");
  }
  return false;
}

static void finish(cui_ctx *ui, cui_id anchor, bool close, bool was_open) {
  if (close) {
    cui_popover_close(ui, "panel");
  }
  if (close || (was_open && !cui_popover_is_open(ui, "panel") &&
                !cui_mouse_down(ui, CUI_MOUSE_LEFT))) {
    cui_focus_id(ui, anchor);
  }
  cui_pop_id(ui);
}

/* Keep values in the current half-day when a separate AM/PM switch is shown.
   An off-grid minute moves to the next/previous actual multiple of step. */
static int spin(cui_ctx *ui, const char *id, int value, int limit, int step,
                bool twelve) {
  int next = value;
  cui_push_id(ui, id);
  cui_box(ui, .width = CUI_PX(62), .align = CUI_ALIGN_CENTER, .gap = 2) {
    bool up = cui_icon_button(ui, CUI_ICON_CHEVRON_UP, .size = CUI_SIZE_SM);
    cui_id plus = cui_last_id(ui);
    int shown = twelve && !value ? 12 : value;
    cui_label(ui, cui__frame_printf(ui, "%02d", shown));
    bool down = cui_icon_button(ui, CUI_ICON_CHEVRON_DOWN, .size = CUI_SIZE_SM);
    bool focused = !cui_is_disabled(ui) && (cui_focused_id(ui) == plus ||
                                            cui_focused_id(ui) == cui_last_id(ui));
    if (focused && cui_key_pressed(ui, CUI_KEY_HOME)) {
      next = 0;
    } else if (focused && cui_key_pressed(ui, CUI_KEY_END)) {
      next = limit / step * step;
    } else if (up || (focused && cui_key_pressed(ui, CUI_KEY_UP))) {
      int candidate = (value / step + 1) * step;
      if (candidate <= limit) {
        next = candidate;
      }
    } else if (down || (focused && cui_key_pressed(ui, CUI_KEY_DOWN))) {
      next = value > 0 ? (value - 1) / step * step : 0;
    }
  }
  cui_pop_id(ui);
  return next;
}

bool cui_time_picker_ex(cui_ctx *ui, const char *id, int *hour, int *minute,
                        const cui_time_opts *opts) {
  if (!hour || !minute || *hour < 0 || *hour > 23 || *minute < 0 || *minute > 59) {
    return false;
  }
  cui_time_opts o = opts ? *opts : (cui_time_opts){0};
  int step = o.minute_step > 0 && o.minute_step <= 60 ? o.minute_step : 1;
  int h = *hour, m = *minute;
  const char *value = o.twelve_hour
                          ? cui__frame_printf(ui, "%02d:%02d %s", h % 12 ? h % 12 : 12,
                                              m, h < 12 ? "AM" : "PM")
                          : cui__frame_printf(ui, "%02d:%02d", h, m);
  cui_push_id(ui, id);
  bool was_open = cui_popover_is_open(ui, "panel");
  bool opening = trigger(ui, o.label, value, o.width, CUI_ICON_CLOCK);
  cui_id anchor = cui_last_id(ui);
  bool close = false;
  cui_popover(ui, "panel", .placement = CUI_PLACE_BOTTOM_START, .pad = 8,
              .width = o.twelve_hour ? 212 : 144) {
    cui_box(ui, .dir = CUI_ROW, .gap = 4, .align = CUI_ALIGN_CENTER) {
      int part = spin(ui, "hour", o.twelve_hour ? h % 12 : h, o.twelve_hour ? 11 : 23,
                      1, o.twelve_hour);
      h = part + (o.twelve_hour && h >= 12 ? 12 : 0);
      m = spin(ui, "minute", m, 59, step, false);
      if (o.twelve_hour &&
          cui_button(ui, h < 12 ? "AM###period" : "PM###period", .width = CUI_PX(56))) {
        h = (h + 12) % 24;
      }
    }
    close = cui_button(ui, "Done", .full_width = true);
    if (opening) {
      cui_push_id(ui, "hour");
      cui_focus_id(ui, cui_make_id(ui, CUI_ICON_CHEVRON_UP));
      cui_pop_id(ui);
    }
  }
  finish(ui, anchor, close, was_open);
  bool changed = h != *hour || m != *minute;
  if (changed) {
    cui_request_redraw(ui);
  }
  *hour = h;
  *minute = m;
  return changed;
}

static cui_date shift_month(cui_date date, int shift) {
  date.day = 1;
  date.month += shift;
  if (date.month > 12) {
    date.month = 1;
    date.year++;
  }
  if (date.month < 1) {
    date.month = 12;
    date.year--;
  }
  return date;
}

static void select_day(cui_date_range *r, cui_date date) {
  if (!r->start.month || r->end.month) {
    *r = (cui_date_range){.start = date};
  } else if (cui_date_to_days(date) < cui_date_to_days(r->start)) {
    r->end = r->start;
    r->start = date;
  } else {
    r->end = date;
  }
}

/* Display only dates belonging to this month. Adjacent panels therefore
   never compete for a day ID or insert duplicate keyboard stops. */
static bool month_grid(cui_ctx *ui, cui_date first, cui_date_range *r) {
  int start = cui_date_to_days(first);
  int offset = ((start % 7 + 3) + 7) % 7; /* Monday first, epoch was Thursday. */
  int count = cui_date_to_days(shift_month(first, 1)) - start;
  int low = cui_date_to_days(r->start),
      high = r->end.month ? cui_date_to_days(r->end) : low;
  bool changed = false;
  cui_box(ui, .width = CUI_PX(280), .gap = 4) {
    cui_label(ui, cui__frame_printf(ui, "%s %d", cui__month_short(ui, first.month - 1),
                                    first.year));
    cui_box(ui, .dir = CUI_GRID, .columns = 7) {
      for (int i = 0; i < 7; i++) {
        cui_text(ui, cui__weekday_min(ui, i), .align = CUI_TEXT_CENTER);
      }
      for (int i = 0; i < offset; i++) {
        cui_box(ui, .height = CUI_PX(1)) {
        }
      }
      for (int i = 0; i < count; i++) {
        cui_push_id_int(ui, start + i);
        bool selected = r->start.month && start + i >= low && start + i <= high;
        if (cui_button(ui, cui__frame_printf(ui, "%d", i + 1), .full_width = true,
                       .selected = selected, .variant = CUI_BUTTON_GHOST,
                       .size = CUI_SIZE_SM)) {
          cui_date day = first;
          day.day = i + 1;
          select_day(r, day);
          changed = true;
        }
        cui_pop_id(ui);
      }
    }
  }
  return changed;
}

bool cui_range_calendar(cui_ctx *ui, const char *id, cui_date_range *range,
                        int months) {
  if (!range) {
    return false;
  }
  cui_push_id(ui, id);
  cui_date *first = cui_state(ui, cui_make_id(ui, "view"), sizeof *first);
  if (!first->month) {
    *first = range->start.month ? range->start : cui_date_today();
    if (first->year < 1 || first->year > 9999 || first->month < 1 ||
        first->month > 12) {
      *first = cui_date_today();
    }
    first->day = 1;
  }
  if (months >= 2 && first->year == 9999 && first->month == 12) {
    first->month = 11;
  }
  bool changed = false;
  cui_box(ui, .width = CUI_PX(months >= 2 ? 572 : 280), .gap = 4) {
    cui_box(ui, .dir = CUI_ROW) {
      if (cui_icon_button(ui, CUI_ICON_CHEVRON_LEFT, .size = CUI_SIZE_SM,
                          .disabled = first->year <= 1 && first->month == 1)) {
        *first = shift_month(*first, -1);
      }
      cui_spacer(ui);
      if (cui_icon_button(ui, CUI_ICON_CHEVRON_RIGHT, .size = CUI_SIZE_SM,
                          .disabled = first->year >= 9999 &&
                                      first->month >= (months >= 2 ? 11 : 12))) {
        *first = shift_month(*first, 1);
      }
    }
    cui_box(ui, .dir = CUI_ROW, .gap = 12) {
      changed = month_grid(ui, *first, range);
      if (months >= 2) {
        changed |= month_grid(ui, shift_month(*first, 1), range);
      }
    }
  }
  if (changed) {
    cui_request_redraw(ui);
  }
  cui_pop_id(ui);
  return changed;
}

static const char *date_text(cui_ctx *ui, cui_date d) {
  return cui__frame_printf(ui, "%04d-%02d-%02d", d.year, d.month, d.day);
}

bool cui_date_range_picker_ex(cui_ctx *ui, const char *id, cui_date_range *range,
                              const cui_date_range_opts *opts) {
  if (!range) {
    return false;
  }
  cui_date_range_opts o = opts ? *opts : (cui_date_range_opts){0};
  const char *value = o.placeholder ? o.placeholder : "Pick a date range";
  if (range->start.month) {
    value = cui__frame_printf(ui, "%s – %s", date_text(ui, range->start),
                              range->end.month ? date_text(ui, range->end) : "…");
  }
  cui_push_id(ui, id);
  bool was_open = cui_popover_is_open(ui, "panel");
  trigger(ui, o.label, value, o.width, CUI_ICON_CALENDAR);
  cui_id anchor = cui_last_id(ui);
  bool changed = false;
  bool wide = cui_viewport_size(ui).x >= 620;
  cui_popover(ui, "panel", .placement = CUI_PLACE_BOTTOM_START, .pad = 8,
              .width = wide ? 588 : 296) {
    if (!o.no_presets) {
      cui_box(ui, .dir = CUI_ROW, .gap = 6) {
        bool today = cui_button(ui, "Today", .size = CUI_SIZE_SM);
        bool week = cui_button(ui, "Last 7 days", .size = CUI_SIZE_SM);
        if (today || week) {
          range->end = cui_date_today();
          range->start =
              cui_date_from_days(cui_date_to_days(range->end) - (week ? 6 : 0));
          changed = true;
        }
      }
    }
    changed |= cui_range_calendar(ui, "days", range, wide ? 2 : 1);
  }
  finish(ui, anchor, changed && range->end.month, was_open);
  return changed;
}
