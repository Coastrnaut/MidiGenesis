# Research: MG-3940 resume choice

- Decision: read resumable items from `SessionService::load` (`SessionView::tasks`, `TaskState`). Rationale: it is the saved
  state the core already uses for resume; no core change. Alternatives: the store's attempts list (no per-task filter in
  the interface; would need a core change).
- Decision: "runs started" = history transitions into Running. Rationale: derivable from the saved history; it grows only
  when a run really starts, so it proves no resend. Alternative: request journal entries (needs the journal in the bar).
- Decision: size class from `QScreen::availableGeometry()` of the screen at the window centre, read once. Rationale: the
  spec's clarifications; Qt reports the area minus task bars. Alternative: the window size (does not reflect the screen).
- Decision: thresholds 1024 / 1920 px with 16:9 thumbnails. Rationale: common laptop and full-HD widths. Alternative:
  device-pixel based classes (the offscreen platform has ratio 1, so tests could not tell them apart).
- Decision: a chooser seam instead of exec() in tests. Rationale: offscreen tests must not block on a modal loop.
