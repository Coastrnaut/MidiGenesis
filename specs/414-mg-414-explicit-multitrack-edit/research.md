# Research: MG-414 Explicit multitrack edit

Notes: docs/round3/research/explicit-multitrack-edit.md.

## Decision 1: Explicit mode with chosen tracks

- Rationale: S426 (Focus off: edits apply to all selected clips), S501 (several regions edited together; a tag
  counts selected events and regions), S504 (modes must be visible; avoid modes where slips are costly unless clearly
  shown).
- Alternatives: implicit multi-track editing by selecting across ghosts (rejected: MG-412/413 guarantees).

## Decision 2: Show the scope and confirm before bulk edits; rely on undo

- Rationale: S505 (preview results, confirm before consequential actions without overusing confirmations, support
  undo). Confirmation is once per scope, not per edit, to avoid training users to click through.
- Alternatives: confirm every bulk edit (rejected: confirmation fatigue per S505); no confirmation (rejected: scope).

## Decision 3: Verification in the edit path

- Rationale: constitution (locks, scope and stale checks precede every mutation); a single authority (sink) for all
  input routes. S502: one undoable command per user action.
