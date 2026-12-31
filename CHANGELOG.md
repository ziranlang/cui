# Changelog

## Unreleased

- Ship the C sources used by installed widget controls.
- Show named series and individual values alongside stacked dot chart totals.
- Align automatic-direction text with the first strong character in portable builds.

- Start new crops at the largest centered rectangle for the requested aspect ratio.
- Honor Gantt and funnel heights and let users scroll through clipped rows.
- Enable native CUI grids, timelines, profilers, media controls and visualization widgets.
- Add native log and terminal buffers, developer panels and curve interpolation.
- Expose the pinned CUI voice controls and regex search to native callers.

- Select inclusive date ranges and stepped times with the keyboard or pointer.

- Convert Gregorian dates to and from days since 1970, including dates before the epoch.

- Include the native form editing headers in the package and speed up batched edits.

- Let adjacent controls receive consecutive clicks without an idle frame between them.

- Support keyboard navigation in native toggle groups and timed two-step confirmation buttons.

- Start dark surfaces without flashing a light background.

- Speed up caret movement and selection in long ASCII and multilingual fields with batched SSE2 counts and portable word scans.
- Preserve fractional slider edits in decimal-comma locales.

- Apply assistive slider edits before painting and speed up long text selections.

- Place accessible controls correctly on systems with a decimal comma.

- Route Enter and Space through semantic button activation on native and web
  hosts, including buttons focused outside the CUI engine.

- Read line-chart series from the public array contract without runtime Lua
  table helpers; language modules adapt their containers before the call.
- Restore the types of all 12 public CUI calls in ZX01 descriptors and generated bindings.

- Export the shared native CUI operations from a portable C99 package entry.

- Declare BSD-3-Clause in the package manifest and include the license in the package.

- Keep keyboard focus inside dialogs opened with a pointer so Escape works
  immediately.

- Expose individual CUI controls to assistive technology, including modal
  focus, range values and actions. Add `textarea` for multiline editing and
  remove the binding's fixed 4095-byte field buffer.
- Add a CUI surface with layout, text, buttons, text entry, sliders, dialogs
  and line charts to the Ziran UI lifecycle.
- Move frame, pointer, and raster state into a C engine shared by the hosts.
