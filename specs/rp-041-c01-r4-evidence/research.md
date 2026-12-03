# Research: Evidence C01-R4 (RP-041)

## D1 Identity for Composer's Assistant
- **Decision**: OpenAlex lookup by DOI 10.5281/zenodo.10265291 and by arXiv 2301.12525; resolve doi.org to confirm
  the ISMIR 2023 Zenodo record (title, author, year).
- **Rationale**: Zenodo DOIs are DataCite-registered; the umbrella allows DataCite.
- **Alternatives**: Crossref (rejected: does not hold DataCite DOIs).

## D2 Version read
- **Decision**: Read the cached arXiv versions; state "arXiv v<N> read" in limitations; for Composer's Assistant
  optionally compare Table 1-2 with the open ISMIR PDF on Zenodo if time allows (download to `docs/pdf/` only if open).
- **Alternatives**: Treat arXiv as published (rejected: not verified).

## D3 Directness
- **Decision**: direct for both if the locator shows a selected span (track/bar/measure) regenerated in symbolic
  multi-track music with the rest as fixed context.

## D4 Note structure
- S1: DeepBach, the Anticipatory Music Transformer and MMM establish regeneration of a selected span with fixed
  context. S2: SketchNet, Composer's Assistant and MusIAC test it on symbolic music with measured infill quality
  against context or originals. S3: jointly, a selected span can be changed while the rest is held fixed and
  conditions the change. S4: concession — preservation is by construction and unmeasured, and infills rate below
  originals (SketchNet) or lack direction (Composer's Assistant expert), so locality does not imply seamlessness.
