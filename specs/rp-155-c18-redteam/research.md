# Research decisions: RP-155

- **Deviation (OpenAlex exhausted)**: a single OpenAlex probe at start returned HTTP 429 `daily_budget` (retry after
  ~7.8 h, midnight UTC). Decision: run every preregistered query on Crossref `query.bibliographic` (`rows=10`, offsets
  0 and 10) and on DataCite `/dois?query=` (`page[size]=15`), logging each call with `source` and a note naming the
  deviation. OpenAlex identity checks for included works are deferred to the rerun task (T-rerun in tasks.md).
  **Rationale**: brief forbids adding funds and requires >= 15 screened per query. **Alternatives**: arXiv API
  (forbidden), Semantic Scholar (blocked), waiting for reset (blocks the feature).
- **Decision**: Screening by title (+ abstract where the source returns one); stance judged against the reason text;
  full text read only for inclusion candidates. **Rationale**: ~1000 rows.
- **Decision**: Evidence restricted to open-access PDFs (arXiv, ISMIR proceedings, OA publisher). **Rationale**: sha256
  and locator verification need a local copy; paywall bypass forbidden.
- **Decision**: Directness: music reasons are direct when measured on real music collections (audio or symbolic) or
  music generation; R4 diversity-metric works from NLP/vision are indirect, `music_domain=false`.
- **Decision**: Known landmark works reached by citation chasing from included works may be verified and included,
  flagged `found_by: citation`, and are excluded from base-rate counts.
- **Decision**: Stance counted once per reason per work (dedup on work_key within a reason).
