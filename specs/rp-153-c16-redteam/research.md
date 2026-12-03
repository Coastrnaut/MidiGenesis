# Research decisions: RP-153

- **Decision**: Crossref `query.bibliographic` (2 pages x 10) as primary source, DataCite arXiv client (10) as
  supplement. **Rationale**: OpenAlex returned HTTP 429 `daily_budget` on 2026-12-03; the brief forbids adding funds and
  names Crossref/DataCite as fallbacks. **Alternatives**: wait for OpenAlex reset (blocks the run); Europe PMC (weak
  coverage of music informatics).
- **Decision**: Stance judged against the reason text as worded (spec Clarifications). **Rationale**: keeps base rates
  comparable across red teams. **Alternatives**: judge against the revised claim only (would hide failures the original
  wording invites).
- **Decision**: directness: direct only for symbolic music measurements. **Rationale**: paper convention for music
  claims. **Alternatives**: count audio generation as direct (too generous).
- **Decision**: Known-item lookups (e.g. a microtiming-groove experiment recalled from prior knowledge) are logged as
  separate search calls with `query` = the title, so every included work has a logged path. **Rationale**:
  transparency of the screening trail.
