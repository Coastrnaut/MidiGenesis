# Data model: MG-413 Focus mode

| Entity | Fields | Rules |
|---|---|---|
| EditScope | mode (Focus/MultiTrack), tracks (ascending IDs), excluded {trackId, reason} | Focus: [active] when visible, editable, track unlocked; else empty with reason no_active/hidden/not_editable/track_locked/unknown_track; token "focus:<id>" |
| NoteTarget | noteId, trackId | trackId recorded at gesture start; must still own the note at apply |
| NoteEdit | kind Move/Resize/Delete/Velocity, targets (1..100,000, unique), deltaTick, deltaPitch, deltaDuration, deltaVelocity, scopeToken | Non-zero delta for Move/Resize/Velocity; label "<Verb> N note(s) in K track(s)" |
| RollGesture state | Idle/Pressed/Dragging; selection (NoteTarget, ascending noteId); press point; kind; preview deltas | Transient; never persisted |
| GestureResult | kind None/SelectionChanged/Edit/Refused; edit; code; message | Refused codes: pianoroll.no_edit_scope, pianoroll.ghost_not_editable, pianoroll.note_locked, pianoroll.empty_selection |

Validation codes (validateEdit): pianoroll.edit_empty, edit_too_large, edit_duplicate_target, edit_noop, scope_changed,
out_of_scope, note_missing, note_track_mismatch, track_locked, note_locked, edit_out_of_range.
