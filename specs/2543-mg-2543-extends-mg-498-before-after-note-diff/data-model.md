# Data Model: MG-2543

## DroppedAddition (new, gen)
- `start` (Tick): onset of the layer note.
- `pitch` (int 0..127).
- `after` (bool): true when the onset is at or after the region end, false when before the region start.

## ApplyOutputReport (extended)
Existing: `layer`, `track`, `created`, `removed`, `added`, `dropped`, `clipped` (unchanged meaning).
New: `droppedNotes` (vector<DroppedAddition>, layer note order, size == dropped), `layerNotes` (size_t),
`layerEnd` (Tick, end of the layer's last-ending note, 0 for an empty layer), `writtenEnd` (Tick, end of the
last-ending written note after clipping, 0 when nothing written), `regionStart`, `regionEnd` (Tick).

Invariants: `added + dropped == layerNotes`; `writtenEnd <= regionEnd`; every dropped note has start < regionStart
or start >= regionEnd.
