# Research decisions: RP-145

- **Decision**: OpenAlex `search=` over works, per-page 10, pages 1 and 2 (20 hits), screen the top 15+ per call; Crossref `query.bibliographic` rows 15 for a subset of queries as a second index.
  **Rationale**: brief caps per-page at 10 but requires 15+ screened. **Alternatives**: Semantic Scholar (blocked), Google Scholar (bot-check).
- **Decision**: Screening by title/abstract into opposes/supports/mixed/irrelevant against the original reason text; dedupe per reason.
  **Rationale**: clarify session. **Alternatives**: per-hit rows (inflates counts).
- **Decision**: Inclusion only with OA full text cached and the locator read; otherwise excluded "no OA full text".
  **Rationale**: FR-005. **Alternatives**: abstract-only inclusion (rejected, unverifiable).
- **Decision**: Directness: all four C08 reasons are music-format claims, so direct = measured on symbolic music files/encodings/generation.
- **Decision**: Phase 2 reads `git show HEAD:docs/lab/paper/evidence/literature/C08.json` and the working copy; audit the working copy and note diffs.
