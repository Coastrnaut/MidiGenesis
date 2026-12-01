# Research: MG-421 Move and resize

Sources S610, S611 (docs/research/sources.json; notes in docs/round3/research/move-and-resize.md).

## Axis constraint

- Decision: Shift held during a move drag constrains it to the axis with the larger pixel displacement since the press (ties: time), re-evaluated on every move; releasing Shift restores the free move.
- Rationale: S611 documents a "limit dragging to one direction" option that locks to the first drag direction to avoid accidental transposition or timing changes, with Shift switching the behaviour during a drag. A modifier keeps the default free move unchanged (NFR-003) and the dynamic choice lets the musician correct an early wrong direction without releasing.
- Alternatives: Lock to the first direction until release (S611 default; rejected: needs a release to correct); a persistent preference (later, if wanted).

## Edge handles

- Decision: Start and end handles (4 px each) on notes at least 8 px wide; narrower notes keep the existing end-handle rule; with snapping the dragged edge lands on the grid.
- Rationale: S610 (10.5.5) describes changing length by dragging either edge, snapping once past a grid line, an override modifier, and Shift+arrow keyboard resizing; we keep our existing Alt override and map keyboard edge resizing to Alt+Shift/Alt+Ctrl arrows because Shift+arrows already nudge here.
- Alternatives: Only end handle (status quo); handles proportional to width (rejected: tiny notes become unmovable).

## Cancellation

- Decision: Escape, focus loss, scope/tool change and a song change cancel; the song is never written during the drag, and the pre-press selection is restored.
- Rationale: S610 does not document drag cancellation (undo only); Round 3 rules require transient drag state and exact restore, so cancellation is ours.

## Non-positive length

- Decision: Preview clamps at one tick (one grid step for the pressed note with snapping); the edit path refuses with `pianoroll.edit_nonpositive_length`.
