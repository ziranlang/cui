#include "surface.h"
#include "zx/ui/builder.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

const char zx_cui_rgba[] = "image/x-ziran-rgba";

enum { IMAGE_HEADER = 8, MAX_EDGE = 8192, MAX_PIXELS = 16777216 };

struct CuiImages {
  ZxRuntime *runtime;
  CuiSurface *surfaces;
  int base, serial;
};

static int load(void *owner, int id, const unsigned char **bytes, size_t *length,
                const char **mime, int *edge) {
  CuiImages *images = owner;
  for (CuiSurface *s = images->surfaces; s; s = s->next) {
    if (s->image == id) {
      *bytes = s->pixels;
      *length = IMAGE_HEADER + (size_t)s->width * s->height * 4;
      *mime = zx_cui_rgba;
      *edge = 0;
      return 1;
    }
  }
  return 0;
}

static void dispose(void *data) {
  CuiSurface *s = data;
  if (s->images) {
    CuiImages *images = s->images;
    CuiSurface **link = &images->surfaces;
    while (*link != s) {
      link = &(*link)->next;
    }
    *link = s->next;
    if (!images->surfaces) {
      zx_image_provider_close(images->runtime, images);
      free(images);
    }
  }
  zx_cui_engine_close(&s->engine);
  free(s->pixels);
  free(s->id);
  free(s);
}

static const ZxClass surface_class = {.name = "CuiSurface", .finalize = dispose};

CuiSurface *zx_cui_surface(ZxValue value) {
  return zx_check_userdata(&value, 1, 0, &surface_class, "CUI surface");
}

cui_ctx *zx_cui_frame(const ZxValue *args, size_t count) {
  CuiSurface *s = zx_check_userdata(args, count, 0, &surface_class, "CUI widget");
  if (!s->building) {
    zx_error("CUI widgets must be submitted during the surface draw callback");
  }
  return s->engine.ui;
}

ZxValue zx_cui_property(ZxRuntime *r, ZxValue object, const char *name) {
  return zx_get(r, object, zx_utf8(r, name));
}

static double property_number(ZxRuntime *r, ZxValue object, const char *name) {
  ZxValue value = zx_cui_property(r, object, name);
  return value.type == ZX_NUMBER && isfinite(value.number) ? value.number : 0;
}

static CuiImages *register_surface(ZxRuntime *r, CuiSurface *s) {
  CuiImages *images = NULL;
  bool has_slot = false;
  for (size_t i = 0; i < ZX_IMAGE_PROVIDERS; i++) {
    has_slot |= !r->image_providers[i].load;
    if (r->image_providers[i].load == load) {
      images = r->image_providers[i].host;
      break;
    }
  }
  if (!images) {
    if (!has_slot) {
      zx_error("no image provider slots remain for CUI");
    }
    images = calloc(1, sizeof *images);
    if (!images) {
      zx_error("cannot allocate CUI image provider");
    }
    images->runtime = r;
    images->base = zx_image_provider(r, load, NULL, images);
  }
  s->next = images->surfaces;
  images->surfaces = s;
  return images;
}

ZxValue zx_cui_create(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  char *id = zx_check_string(r, args, count, 0, NULL, "cui.create");
  size_t length = strlen(id);
  if (length == 0 || length > 240) {
    free(id);
    zx_error("cui.create requires a nonempty element ID of at most 240 bytes");
  }
  const char suffix[] = "-cui-editor";
  CuiSurface *s = calloc(1, sizeof *s + length + sizeof suffix);
  if (!s) {
    free(id);
    zx_error("cannot allocate CUI surface");
  }
  s->id = id;
  s->editor = (char *)(s + 1);
  memcpy(s->editor, id, length);
  memcpy(s->editor + length, suffix, sizeof suffix);
  ZxValue value = zx_userdata(r, &surface_class, s, zx_void());
  if (!zx_cui_engine_init(&s->engine)) {
    zx_error("cannot initialize CUI engine");
  }
  s->images = register_surface(r, s);
  return value;
}

static void size_surface(CuiSurface *s, int width, int height) {
  if (s->width == width && s->height == height) {
    return;
  }
  unsigned char *pixels = realloc(s->pixels, IMAGE_HEADER + (size_t)width * height * 4);
  if (!pixels) {
    zx_error("cannot allocate CUI pixels");
  }
  s->pixels = pixels;
  s->width = width;
  s->height = height;
  for (int i = 0; i < 4; i++) {
    pixels[i] = (unsigned char)(width >> (i * 8));
    pixels[4 + i] = (unsigned char)(height >> (i * 8));
  }
}

static ZxValue frame(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  CuiSurface *s = zx_cui_surface(self.heap->items[0]);
  double time = zx_check_number(args, count, 0, "CUI frame");
  ZxValue bounds = r->bounds ? r->bounds(r, s->id) : zx_void();
  if (bounds.type == ZX_VOID) {
    return zx_boolean(0);
  }
  double width = property_number(r, bounds, "width");
  double height = property_number(r, bounds, "height");
  if (width < 1 || height < 1) {
    return zx_boolean(0);
  }
  if (width > MAX_EDGE || height > MAX_EDGE || width * height > MAX_PIXELS) {
    zx_error("CUI surface dimensions exceed the live image limit");
  }
  size_surface(s, (int)width, (int)height);
  ZxValue theme = self.heap->items[2];
  bool dark = theme.type == ZX_FUNCTION && zx_truth(zx_call(r, theme, NULL, 0));
  double seconds = s->last_frame > 0 ? (time - s->last_frame) / 1000 : 0;
  s->last_frame = time;
  zx_cui_engine_begin(&s->engine, s->width, s->height, (float)fmax(0, seconds), dark);
  s->building = true;
  ZxValue result;
  int ok = zx_protected_call(r, self.heap->items[1], NULL, 0, &result);
  s->building = false;
  zx_cui_engine_end(&s->engine);
  if (!ok) {
    zx_throw(r, result);
  }
  bool keyboard = cui_wants_keyboard(s->engine.ui);
  if (r->focus && (keyboard || s->focus_editor) && keyboard != s->focus_editor) {
    r->focus(r, keyboard ? s->editor : s->id, 0, 0);
  }
  s->focus_editor = keyboard;
  if (!zx_cui_engine_render(&s->engine, s->pixels + IMAGE_HEADER, s->width, s->height,
                            s->width * 4)) {
    return zx_boolean(0);
  }
  if (s->images->serial >= ZX_IMAGE_SPAN - 1) {
    zx_error("CUI image version limit reached");
  }
  s->image = s->images->base + ++s->images->serial;
  return zx_boolean(1);
}

static ZxValue picture(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)args;
  (void)count;
  CuiSurface *s = zx_cui_surface(self.heap->items[0]);
  if (!s->image) {
    return zx_void();
  }
  ZxValue keys[] = {zx_utf8(r, "__ziranImage"), zx_utf8(r, "mime")};
  ZxValue values[] = {zx_number(s->image), zx_utf8(r, zx_cui_rgba)};
  ZxUiProperty props[] = {
      {"src", zx_object(r, keys, values, 2)},
      {"alt", zx_utf8(r, "")},
      {"style",
       zx_utf8(
           r, "position:absolute;inset:0;width:100%;height:100%;pointer-events:none")}};
  return zx_ui_element(r, "img", props, 3, NULL, 0);
}

static ZxValue pointer(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  CuiSurface *s = zx_cui_surface(self.heap->items[0]);
  CuiPointerAction action = (CuiPointerAction)self.heap->items[1].number;
  CuiPointerEvent event = {.action = action};
  if (count && action != CUI_POINTER_LEAVE && action != CUI_POINTER_CANCEL) {
    ZxValue bounds = r->bounds ? r->bounds(r, s->id) : zx_void();
    event.has_position = true;
    event.x = property_number(r, args[0], "clientX") - property_number(r, bounds, "x");
    event.y = property_number(r, args[0], "clientY") - property_number(r, bounds, "y");
  }
  if (action == CUI_POINTER_DOWN && s->focus_editor && r->focus) {
    r->focus(r, s->editor, 0, 0);
  }
  if (action == CUI_POINTER_WHEEL && count) {
    double mode = property_number(r, args[0], "deltaMode");
    double scale = mode == 1 ? 1 : mode == 2 ? s->height / 44.0 : 1.0 / 44;
    event.scroll_x = -property_number(r, args[0], "deltaX") * scale;
    event.scroll_y = -property_number(r, args[0], "deltaY") * scale;
  }
  zx_cui_engine_pointer(&s->engine, &event);
  return zx_boolean(action != CUI_POINTER_MOVE && action != CUI_POINTER_LEAVE);
}

static cui_key key_for(const char *name) {
  static const char *const names[] = {"Tab",     "Enter",     "Escape",    "Backspace",
                                      "Delete",  " ",         "ArrowLeft", "ArrowRight",
                                      "ArrowUp", "ArrowDown", "Home",      "End",
                                      "PageUp",  "PageDown"};
  for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
    if (!strcmp(names[i], name)) {
      return (cui_key)(CUI_KEY_TAB + i);
    }
  }
  if (name[0] && !name[1]) {
    int c = name[0] | 32;
    if (c >= 'a' && c <= 'z') {
      return (cui_key)(CUI_KEY_A + c - 'a');
    }
  }
  return CUI_KEY_NONE;
}

static ZxValue keydown(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  CuiSurface *s = zx_cui_surface(self.heap->items[0]);
  if (!count) {
    return zx_boolean(0);
  }
  char *name = zx_to_utf8(r, zx_cui_property(r, args[0], "key"));
  cui_key key = key_for(name);
  free(name);
  bool ctrl = zx_truth(zx_cui_property(r, args[0], "ctrlKey"));
  bool shift = zx_truth(zx_cui_property(r, args[0], "shiftKey"));
  if (key == CUI_KEY_NONE || (key >= CUI_KEY_A && (!ctrl || key != CUI_KEY_A)) ||
      (key == CUI_KEY_SPACE && s->focus_editor)) {
    return zx_boolean(0);
  }
  int mods = (ctrl ? CUI_MOD_CTRL : 0) | (shift ? CUI_MOD_SHIFT : 0);
  cui_input_key(s->engine.ui, key, true, mods);
  cui_input_key(s->engine.ui, key, false, mods);
  return zx_boolean(1);
}

static ZxValue editor_input(ZxRuntime *r, ZxValue self, const ZxValue *args,
                            size_t count) {
  CuiSurface *s = zx_cui_surface(self.heap->items[0]);
  char *text = zx_check_string(r, args, count, 0, NULL, "CUI text input");
  cui_input_text(s->engine.ui, text);
  free(text);
  return zx_void();
}

ZxValue zx_cui_view(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  if (count < 2 || args[1].type != ZX_FUNCTION) {
    zx_error("cui.view requires a draw callback");
  }
  CuiSurface *s = zx_cui_surface(args[0]);
  ZxValue captures[] = {args[0], args[1], count > 2 ? args[2] : zx_void()};
  ZxValue key = zx_native_closure(r, keydown, captures, 1);
  ZxUiProperty editor[] = {
      {"id", zx_utf8(r, s->editor)},
      {"value", zx_utf8(r, "")},
      {"tabIndex", zx_number(-1)},
      {"aria-label", zx_utf8(r, "CUI text entry")},
      {"style",
       zx_utf8(r,
               "position:absolute;width:1px;height:1px;opacity:0;pointer-events:none")},
      {"onInput", zx_native_closure(r, editor_input, captures, 1)}};
  ZxValue children[] = {zx_native_closure(r, picture, captures, 1),
                        zx_ui_element(r, "input", editor, 6, NULL, 0)};
  ZxUiProperty props[] = {
      {"id", zx_utf8(r, s->id)},
      {"tabIndex", zx_number(0)},
      {"style", zx_utf8(r, "position:relative;width:100%;height:100%;overflow:hidden;"
                           "touch-action:none")},
      {"onKeyDown", key},
      {"onFrame", zx_native_closure(r, frame, captures, 3)},
      {"onPointerDown", zx_void()},
      {"onPointerMove", zx_void()},
      {"onPointerUp", zx_void()},
      {"onPointerCancel", zx_void()},
      {"onPointerLeave", zx_void()},
      {"onWheel", zx_void()}};
  for (int i = 0; i <= CUI_POINTER_WHEEL; i++) {
    ZxValue capture[] = {args[0], zx_number(i)};
    props[5 + i].value = zx_native_closure(r, pointer, capture, 2);
  }
  return zx_ui_element(r, "div", props, sizeof props / sizeof *props, children, 2);
}
