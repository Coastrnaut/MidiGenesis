# Data model: MG-3840

- **FlowCheck**: `QString check(Plant)`; empty = the flow held; otherwise "<step>: <reason>".
- **Plant** per flow: W7-43 `rehide` (the dock is hidden again after its command); W7-47 `locked` (every track
  locked); W7-54 `configured-none` (automatic source, nothing configured); W7-67 `stale-preview` (the person changes
  the previewed bars after the preview); W7-118 `complete` (nothing missing; the "does not start" check must report it started).
- **RuntimeCase** (W7-118): name, PATH, folder, expected (exit non-zero within 30 s, or for the plugin case the stderr text and then exit or a stop at the fatal-error box).
