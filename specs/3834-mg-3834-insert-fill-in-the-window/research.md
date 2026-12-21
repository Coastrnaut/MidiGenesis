# Research: insert a drum fill from the window

- **Decision**: use `edit::regenerateRegion` with the explicit strategy `tr_drum_fill` over the bar before the section.
  **Rationale**: it works on any song (the window's song need not have an MGL plan), already keeps locked notes, locked
  sections and region locks, verifies that nothing outside the bar changed, and keeps the part's engine name.
  **Alternatives**: `mgl::planFill` / the MCP transaction (need a plan; would also recompile it), a new generator (out of
  scope).
- **Decision**: refuse (`regen.locked`) when a lock covers the part or any of the fill bar; keep single locked notes.
  **Rationale**: a fill with a locked hole at the end is not the fill that was asked for; a single locked hit is the
  person's own accent. `regenerateRegion` refuses only when the whole bar is locked, so the partial case is checked here.
- **Decision**: keep and stale rule by `tl::songFingerprint`, as in section edits and shortening.
  **Rationale**: one rule in the panel; works with and without a workspace.
- **Decision**: show the changes on the piano roll with `setProposalPreview` (MG-427).
  **Rationale**: it is read-only, bound to the shown song, spoken in the roll's description and drops itself when the
  song changes.
- **Decision**: the seed is a small "Variation" number, default 1.
  **Rationale**: repeatable and speakable; no hidden randomness.
