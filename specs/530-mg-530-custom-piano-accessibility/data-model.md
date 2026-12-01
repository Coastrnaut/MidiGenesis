# Data model: MG-530 Custom piano accessibility

All entities are derived view state; nothing is persisted or written to the workspace.

## NoteStates

| Field | Meaning |
|---|---|
| cursor | note is the keyboard note cursor (MG-419) |
| selected | note is in the gesture selection |
| locked | note lock or track lock (scene `NoteItem::locked`) |
| context | note's track is not in the current edit scope (ghost/context) |
| outsideView | note rectangle does not intersect the view (only the cursor note can be) |

## NoteWording

| Field | Meaning |
|---|---|
| timeMap | meter and ppq for bar/beat and length words (nullable: ticks only) |
| trackNumber | 1-based song-order number |
| trackName | song track name (may be empty) |
| drumNames | true when the track shows MG-426 drum lanes (percussion channel, not pitch view): the GM percussion name is added |

## AccessibleNote / AccessibleNoteList

| Field | Meaning |
|---|---|
| noteId, trackId | stable identity (item identity never changes) |
| states | NoteStates |
| rect | drawn note rectangle in view pixels |
| list.notes | ordered: start, pitch descending, track, note ID; cursor (outside) appended |
| list.inView | notes in view before the cap |
| list.listed | min(inView, cap): notes in view listed in order |
| list.capped | inView > cap |

## Invariants

- At most `kMaxAccessibleNotes` + 1 entries (cap plus a cursor appended outside the view or beyond the cap).
- No two entries share a note ID.
- Building the list never changes scene, order, viewport, scope or selection.
