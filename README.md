# CUI for Ziran

Declare `ziran/cui` in the app's `ziran.toml`, run `ziran update`, and import
`ziran/cui/cui` from TypeScript or `require("ziran.cui.cui")` from Lua.
Try the [live CUI examples](https://ziran-lang.org/cui) or see
[the sampling console](https://git.waozi.xyz/ziran/ziran/src/branch/master/tests/coverage/cui/console.tsx).

Create one surface for each mounted view, with a unique element ID. Claim
an explicitly sized parent in the Ziran layout, then pass a draw callback to
`view`. Submit controls from that callback. Keep editable values in your app
and write back the values returned by `input`, `textarea`, `slider` and `dialog`.
`button` returns true on activation. A dialog callback may return false to close
it.
Use an optional theme callback to pass the app's current dark-mode state.

CUI lays out controls and handles widget interactions in C. Its software
renderer produces a live RGBA image in the existing Ziran scene. Ziran owns
the window, viewport measurement, pointer capture and text entry. Each heading,
label, button, text field, slider, dialog and chart has a corresponding element
in the Ziran accessibility tree. The painted image is hidden from that tree.
When a dialog opens, its controls receive focus and replace the underlying
surface controls in the tree until dismissal.

Use `input(surface, id, placeholder, value)` for a single line. For wrapped text
with line breaks and scrolling, use `textarea(surface, id, placeholder, value,
height)`. The optional height defaults to 96 points. Give each field a distinct
ID and a descriptive placeholder, which also names the field for assistive
technology. Both controls accept the full host value, including pasted text.

Upstream source, font licenses and attribution are listed in [UPSTREAM.md](UPSTREAM.md).

The current `.zx` entry contains the typed bindings. The target build compiles
the CUI engine, widgets and rasterizer listed in `native.json`. `engine.c`
accepts viewport dimensions, elapsed time and pointer input and renders RGBA.
`surface.c` connects the Ziran scene and image provider to that interface.
`semantics.c` maps each frame's controls to host elements and synchronizes
focus, selection, values and actions with their CUI IDs.
