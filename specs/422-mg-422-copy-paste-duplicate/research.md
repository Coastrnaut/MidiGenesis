# Research: MG-422 Copy paste duplicate

Sources S612, S613 (docs/research/sources.json; notes in docs/round3/research/copy-paste-duplicate.md).

## Placement

- Decision: Paste at a bar (pointer bar, else after the last paste/copied group) keeping the group's in-bar offset; duplicate at the bar after the group's last bar.
- Rationale: S613 places pasted notes at the playhead and offers an explicit destination and number of copies; S612 pastes at the insert marker and duplicates material after a selected range. The roll has no playhead of its own yet, so the bar under the pointer (or the next bar) is the explicit, visible destination; keeping the in-bar offset keeps the phrase's metric placement across variable meters.
- Alternatives: Paste at the playhead (no roll playhead yet); paste at an exact tick (breaks bar alignment under meter changes).

## Track mapping

- Decision: Explicit mapping modes (same tracks, active track, per-track pairs), refusing unmapped or unavailable targets.
- Rationale: S613 requires selecting the destination track explicitly before copying events across tracks; refusing instead of guessing keeps locked/context tracks safe (MG-413/MG-414).
- Alternatives: Implicit "first editable track" fallback (rejected: silent re-targeting).

## Edit path

- Decision: Reuse the MG-420 Create edit (plus articulation) so IDs come from the song at apply and undo is one step.
- Alternatives: A new Paste edit kind (duplicate authority with Create).
