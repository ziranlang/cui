# CUI source

[yappologistic/CUI](https://github.com/yappologistic/CUI) is distributed under
its MIT license. The `upstream/` files are unmodified from commit
[`5f1f2f0439cbe31f2b42175553859ded51610ac4`](https://github.com/yappologistic/CUI/tree/5f1f2f0439cbe31f2b42175553859ded51610ac4).
They were extracted from the [commit archive](https://codeload.github.com/yappologistic/CUI/tar.gz/5f1f2f0439cbe31f2b42175553859ded51610ac4),
SHA-256 `0a739745591795e17a73846adfcfb1a8888405c99dd838dfdafb387119cd2c48`.
`native.json` identifies the compiled CUI core files and software renderer.
Upstream font and Unicode licenses accompany their source assets.

The pinned header declares `cui_toggle_group_ex` and `cui_confirm_button_ex`
with module-specific behavior. `actions.c` implements these C99
controls with CUI's own button, focus, layout, state and timer APIs. It adds no
host dependency or changes to the vendored sources.

`dates.c` supplies the declared `cui_date_to_days` and `cui_date_from_days`
using the proleptic Gregorian calendar without a time zone. Invalid dates
including the empty selection map to zero. Valid dates beyond the integer
day range saturate at the nearest endpoint.

`pickers.c` supplies `cui_range_calendar`, `cui_date_range_picker_ex` and
`cui_time_picker_ex`, declared without definitions in the pinned sources.
They reuse CUI's calendar strings, buttons, focus, state and popovers. The
first date begins a new range. The second completes it in chronological
order, including both endpoints. The picker shows two months at 620 points
or wider and one below that. Hours and minutes stop at their bounds.
Home and End select the first and last available values. The AM/PM switch
preserves the displayed hour. A zero or invalid step defaults to one minute.

The OpenGL and Vulkan sources and precompiled Vulkan shader header from the
same archive are for desktop renderer conformance tests only. They stay out
of `native.json` so portable applications do not link X11, Wayland, GL or Vulkan.

`cui_voice.c` and `cui_regex.c` come from the same MIT archive and supply the
public waveform, voice note, conversation and regex search APIs directly.

The terminal, tools, curves, developer panels and views, editor, code, loading,
data and actions translation units are unmodified from the same verified MIT
archive. They supply the console buffers, interpolation, HTTP helpers and
required editor and widget dependencies. `controls.c` renames upstream's two
overlapping definitions so callers retain the tested module controls.

The remaining portable widget units in `native.json` are extracted unchanged
from that archive. The file browser stays out of the portable build. Desktop tests compile
`cui_files.c` directly, verified against the pinned Git tree (blob
`12221f009a15050b804999edb9442e118e45890d`).
`additional_pickers.c` isolates the five overlapping date and time symbols,
keeping the module's existing calendar arithmetic and keyboard interactions.

`planning.c` and `visualization.c` wrap the pinned Gantt and funnel functions
in a vertical scroll area when the caller sets a height. Their fixed-size rows
retain their native hit targets. Unconstrained charts keep their natural size.

`photo.c` initializes an empty selection to the largest centered crop described
by the public header, then uses the pinned cropper for drawing and editing.

`direction.c` resolves automatic layout direction with the pinned Unicode
bidirectional classes when the optional text shaping library is disabled.

`instrument.c` uses the pinned dot chart's paint data to show series names and
sample values alongside the total. The public header specifies named readouts
for multiple series. The original painter draws only the total.
