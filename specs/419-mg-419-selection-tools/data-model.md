# Data model: MG-419 Selection tools

View state only.

- **Selection**: ascending NoteTarget (note ID, track ID); editable (unlocked) notes of scope tracks only.
- **SelectMode**: Replace | Add | Toggle (none / Shift / Ctrl).
- **Marquee**: active, range flag (Alt), press point, current point, base selection at press, mode.
- **Note cursor**: note ID or 0; CursorStep Next | Prev | Up | Down; order (start, pitch, ID).
- **IdSelection**: selected targets; rejections {id, reason in missing | out_of_scope | locked}.
- **SelectionSummary**: notes, tracks, ids (<= 8 listed), text "N notes selected in M tracks: a, b" / "No notes selected".
- **SharedSelection.notes**: sorted unique note IDs (new; view state, serial + notification on change).
