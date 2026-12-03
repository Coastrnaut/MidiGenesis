# Research notes: MG-421 Move and resize

Sources: S610, S611 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S610 Ableton Live 12 manual 10.5.4 / 10.5.5 | Notes move by dragging or arrows with grid snapping; either edge can be dragged to change length, snapping past grid lines unless a modifier is held; Shift+arrows resize by the grid; no axis constraint or drag cancellation documented | Start and end handles with snapping, and a keyboard equivalent per edge | End handle only; trim tool; Shift+arrows (conflicts with nudge here) | `core.pianoroll_move`, `test_layered_roll_move` |
| S611 Logic Pro X help "Move notes in the Piano Roll Editor" | A help tag shows time position and signed pitch change while dragging; a preference limits dragging to the first direction until release to avoid accidental transposition or timing changes | Shift-held axis constraint and a live status/accessible text of the change | Lock to the first direction until release; no constraint | Constraint property, descriptions |

Design notes (project decisions):

- The constraint is a held modifier (Shift during the drag), not a preference, and re-evaluated on every move from the
  total displacement (larger pixel distance wins, ties time), so a wrong early direction can be corrected without
  releasing. Shift at press keeps its MG-419 meaning (add to selection).
- Start-handle resizing is its own edit kind (end fixed) through the same EditSink path; a length below one tick is
  refused with `pianoroll.edit_nonpositive_length` by the edit path even if a caller bypasses the gesture clamps.
- Cancellation (Escape, focus loss, scope/tool/song change) is a project decision: neither source documents it; the
  song is never written during a drag and the pre-press selection is restored.

## Limits

- No human evaluation of handle size or the constraint modifier; automated gesture tests only.
