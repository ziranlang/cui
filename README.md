# CUI for Ziran

Declare `ziran/cui` in the app's `ziran.toml`, run `ziran update`, and import
`ziran/cui/cui` from TypeScript or `require("ziran.cui.cui")` from Lua.
See [the sampling console](https://git.waozi.xyz/ziran/ziran/src/branch/master/examples/cui).

Create one surface for each mounted view, with a unique element ID. Claim
an explicitly sized parent in the Ziran layout, then pass a draw callback to
`view`. Submit controls from that callback. Keep editable values in your app
and write back the values returned by `input`, `slider` and `dialog`. `button`
returns true on activation. A dialog callback may return false to close it.
Use an optional theme callback to pass the app's current dark-mode state.

CUI lays out controls and handles widget interactions in C. Its software
renderer produces a live RGBA image in the existing Ziran scene. Ziran owns
the window, viewport measurement, pointer capture and text entry. The CUI
controls are painted to a surface and currently have no individual
accessibility nodes. Text entry is single line and the upstream field supports
up to 4095 UTF-8 bytes through this interface.

Upstream source, font licenses and attribution are listed in [UPSTREAM.md](UPSTREAM.md).

The current `.zx` entry contains the typed bindings. The target build compiles
the CUI engine, widgets and rasterizer listed in `native.json`. `engine.c`
accepts viewport dimensions, elapsed time and pointer input and renders RGBA.
`surface.c` adapts the Ziran scene, focus, and image provider to that interface.
