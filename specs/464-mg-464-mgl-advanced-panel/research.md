# Research: MG-464 MGL advanced panel

## R1 - Confirmation for replacing hand edits

- **Decision**: Require a specific, second explicit action only when compiling would replace music that did not come
  from the current plan (detached plan, or music without an accepted plan); keep the compile of an attached plan
  one-step. The confirmation text names the consequence and how to proceed; undo remains available.
- **Rationale**: S832 (NN/g, confirmation dialogs): confirm only actions with serious consequences, be specific about the
  consequence, avoid routine confirmations that train people to click through, and offer undo. autocreator.md section 5:
  never silently recompile and discard edits.
- **Alternatives**: modal dialog (rejected: blocks offscreen automation and keyboard flow, and the guidance warns against
  generic Yes/No); always confirm (rejected: overuse); refuse outright and force decompile (rejected: out of scope).

## R2 - Binding the confirmation

- **Decision**: Bind to (dry-run revision of source and score, song version token, seed) so any change invalidates it.
- **Rationale**: Same staleness rule as the MG-328 preview token; prevents confirming one thing and compiling another.

## R3 - Draft

- **Decision**: Reuse MG-343 (`setDraftDirty` per edit, checkpoint every 10 s, Save draft, restore on attach).
- **Rationale**: One draft authority; no new storage.

## Sources

S832 (new). Reused: S380 (NN/g heuristics: error prevention, user control).
