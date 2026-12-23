# Research: MG-1636

## R1 Which latency is compensated
- Decision: a stated recording offset (ms) subtracted from each captured note.
- Rationale: captured notes already use the driver's time stamp (`TakeCapture::feed`, `m.timeMs`), so the measured
  handling delay of MG-1434 (`MidiInputService::inputLatencyMs`) is already excluded. What remains is the click's
  output delay plus the key-to-driver delay, which the studio cannot measure without a loopback; DAWs expose it as a
  recording offset.
- Alternatives: use `inputLatencyMs()` (wrong quantity, would move notes twice); auto-measure with a loopback (GUI
  tool, later).

## R2 Where the offset is applied
- Decision: after capture, before `takeToNotes`, on the captured milliseconds; clamped at 0 (the take origin).
- Rationale: the count-in drop rule (MG-1573, `BeforeOrigin::Drop`) keeps reading raw arrival times, so its tests stay
  unchanged; offset 0 returns the take unchanged (FR-003).

## R3 Replace semantics
- Decision: remove the armed track's notes whose start lies in [spanStart, spanEnd), where spanEnd is the stop tick;
  a locked note there, or a region-lock violation, refuses the whole keep.
- Rationale: matches the usual DAW replace-record; notes that start earlier and sound into the span stay (spec edge
  case). Region locks are checked in core so classic `.mgproj` songs get them too.

## R4 One undo step
- Decision: one function, one mutation. The test proves it at the service level: one `commit` makes one version,
  `undoState` depth rises by 1, and `restore(undoTarget, ChangeKind::Undo)` gives the pre-take content.
- Rationale: `StudioDocument::apply` turns one mutation into one undo entry/version (`midi_recorder.cpp:155`).
