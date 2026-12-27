# Research: MG-3494

## R1 Primary path
- Decision: MG-498 `diffNotes(before, after)` gives LabelledNoteChange entries (Added/Removed/Changed with fields from
  track, start, pitch, duration, velocity). The new reader maps them to three sorted id lists.
- Rationale: the same entries the roll overlay draws, so the list and the overlay agree.

## R2 Oracle (separate code)
- Decision: MG-383 `diffEnvelopes(from, to)` NoteChange list: Added -> added, Removed -> removed, Modified/Moved whose
  `fields` intersect {duration, pitch, start, track, velocity} -> changed; changes only in articulation or motif are
  dropped (Clarifications). Separate implementation (workspace version diff vs roll proposal diff).

## R3 Undo versions
- Decision: before = `parents[0]` of the undo revision, after = the undo revision. A revision with no parent is refused
  (`orch.restore_diff.parent`); a merge revision (two parents) still uses parents[0], the branch's previous head.

## R4 Reject
- Decision: the proposal must be in state rejected (`orch.restore_diff.state` otherwise; `orch.restore_diff.unknown`
  for an unknown id). The song is not read, so it cannot be written.
