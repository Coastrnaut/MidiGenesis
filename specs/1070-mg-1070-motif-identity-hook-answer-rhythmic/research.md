# Research: MG-1070

## R1 Exact pitches through MG-223 transforms
- Decision: a `NoteFigure` wraps an MG-223 `Figure` whose degree field holds the note index; pitches live beside it.
- Rationale: MG-223 time transforms keep each note's degree, so the index survives and exact pitches are restored
  without rounding through the scale; the twelve transforms stay unchanged (FR-007).
- Alternatives: a second transform library (duplicate code); degree-only figures (lose chromatic notes).

## R2 Dotted pairing
- Decision: new `dottedPairs` in motif_transforms (F16 single writer), not added to `transformCatalog`.
- Rationale: catalog strategies and fixtures stay byte-identical; the function is used only by motif_develop.

## R3 Landing finding
- Decision: MG-1054 `Finding` with code `motif.landing`.
- Rationale: one finding format for inspector and repair (MG-1055/1057); generators -> analysis edge exists.

## R4 Placement
- Decision: through MG-1059 `makeScopedProposal` (tick-range scope).
- Rationale: clarified; same lock/outside post-check and compare-and-commit acceptance as regeneration.
