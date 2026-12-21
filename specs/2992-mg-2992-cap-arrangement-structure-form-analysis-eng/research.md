# Research: MG-2992

- **Decision**: reuse `formSegment` (checkerboard novelty over a self-similarity matrix, J. Foote 2000, already in the product as MG-920) with its fixed
  parameters. **Rationale**: one way to find changes in the studio. **Alternatives**: a new detector (needs its own validation).
- **Decision**: keep a cut only when the mean rows of up to 4 bars before and after have a cosine below 0.95 (`kFormSameLabel`). **Rationale**:
  the segmenter cuts at the mean novelty, so a song that never changes would still get cuts; the import estimate filters the same way.
  **Alternatives**: using the cuts as they are (would invent boundaries, the very thing the acceptance forbids).
- **Decision**: at least 2 bars are needed on each side. **Rationale**: the segmenter's own minimum (`kFormMinBars`).
- **Decision**: a change belongs to a section within 1 bar. **Rationale**: a pickup or fill moves the audible change by up to a bar; a wider limit would let
  4-bar phrases steal each other's boundaries. **Alternatives**: exact bars only.
- **Limit**: the rows hold which parts play and how much, not pitches; a new melody over the same band is "unknown".
