# Data model: MG-423 Velocity lane

No song schema change; no persistence.

- **EditKind** (appended): `VelocityValues` (Move, Resize, Delete, Velocity, Timing, Create, ResizeStart, VelocityValues).
- **NoteVelocity**: `noteId`, `velocity` 1..127; `NoteEdit::velocities[i].noteId == targets[i].noteId`.
- **VelocityBar**: `noteId`, `trackId`, `x` (viewport pixel of the note start), `velocity` 1..127, `editable` (track in scope, note and track unlocked), `selected`, `context` (track not in scope).
- **VelocityLaneGesture** state: Idle -> Dragging (pressed note, press y, per-note flag) or Ramping (start x/y) -> Idle on release (one edit or none) or cancel (none).
- **VelocityAudition**: sounding pitch (-1 silent), sounding velocity.
