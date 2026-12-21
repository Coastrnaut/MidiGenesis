# Research

- **Decision**: extend `rhythm.apply` with `fill_before`. **Rationale**: it already makes candidates, checks revisions and
  records provenance. **Alternatives**: `rhythm.fill` returns free notes and changes no project; a new tool would repeat
  the candidate path.
- **Decision**: set the engine, regenerate one bar, set the engine back, in one transaction. **Rationale**: the transaction
  is all-or-nothing, so the track never keeps the fill engine. MG-3758 (`planFill`, `src/mgl/fill.cpp`) uses the same
  three steps for the command line.
- **Decision**: the preview is the existing candidate. **Rationale**: the opened project is not touched until promotion.
