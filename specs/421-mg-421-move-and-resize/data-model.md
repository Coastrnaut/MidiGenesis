# Data model: MG-421 Move and resize

No song schema change; no persistence. Transient view state only.

- **EditKind** (appended): `ResizeStart`. Order: Move, Resize, Delete, Velocity, Timing, Create, ResizeStart.
- **NoteEdit (ResizeStart)**: `targets`, `deltaTick` (start += d, duration -= d), `scopeToken`. Valid when every target start + d >= 0 and duration - d >= 1.
- **HitPart** (appended): `ResizeStart`.
- **DragPreview**: `kind` (Move | Resize | ResizeStart), `deltaTick`, `deltaPitch`, `deltaDuration`, `axis` (None | Time | Pitch), `notes`.
- **RollGesture transient state**: `preSelection_` (selection before the press), `constrain_` (Shift held).
- State transitions: Idle -press on body/handle-> Pressed -move beyond 3 px-> Dragging -release-> Idle (one edit or none); Pressed/Dragging -cancel-> Idle with the pre-press selection restored and no edit.
