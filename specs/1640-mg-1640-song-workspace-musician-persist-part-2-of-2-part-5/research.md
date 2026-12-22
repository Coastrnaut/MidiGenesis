# Research: MG-1640

## R1 Reuse of MG-1576
- Decision: `roll::scopedUndo(before = parent, after = version, current = head, scope = all tracks in both, no bars)`.
- Rationale: it already restores notes and track settings of one step, keeps everything else and refuses overlaps
  (`pianoroll.undo_conflict`, up to 20 items). It needs each scope track in all three songs
  (`pianoroll.undo_track_missing`, scoped_undo.cpp:101), hence track add/remove is an unsupported part and a track
  removed later is reported as a conflict.

## R2 Unsupported parts
- Decision: compare parent and version first on locks (track and note `locked` flags, the region-lock metadata key),
  then on title, tempo/meter map, key and key changes, the declared flags, sections,
  chords, motifs, seed and metadata (which also holds region locks and song notes) and the set of track ids; any
  difference → `ws.revert.unsupported_part` naming the first part in that order.
- Rationale: scopedUndo only handles track notes and settings; partial reverts of other parts would be silent loss.

## R3 Error mapping
- `pianoroll.undo_conflict` → `ws.revert.conflict` (message kept); `pianoroll.undo_nothing_in_scope` →
  `ws.revert.nothing`; `pianoroll.track_locked` / `pianoroll.note_locked` → `ws.service.locked`; commit errors pass
  through unchanged (`ws.service.stale`, `ws.service.locked`, `ws.service.read_only`).
