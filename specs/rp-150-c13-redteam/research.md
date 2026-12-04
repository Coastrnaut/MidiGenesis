# Research decisions: RP-150

- **Decision**: OpenAlex `search` with `per_page=10`, pages 1 and 2 (20 hits) per query; Crossref `rows=15` for the
  queries marked (X). **Rationale**: brief caps per-page at 10 and requires >= 15 screened. **Alternatives**: one page of
  15 (rejected: violates per-page cap).
- **Decision**: Screening by title + OpenAlex abstract, stance judged against the reason text; full text read only for
  candidates. **Rationale**: ~700 rows; full text for all is infeasible. **Alternatives**: title-only (too coarse).
- **Decision**: Evidence restricted to open-access PDFs (arXiv preferred, else OA publisher/ISMIR archive). **Rationale**:
  sha256 and locator verification require a local copy; paywall bypass forbidden.
- **Decision**: Directness: for R1, R2 and R4, direct = measured on symbolic music or music generation; for R3, direct =
  optimisation against a metric/reward in a symbolic music generator, otherwise indirect (LLM/text RLHF).
  *Note 2026-12-03 (superseded by the spec's Clarifications, checklist review):* for R3, direct = optimisation against a
  metric or reward in a music generator, symbolic or audio; otherwise indirect (LLM or text RLHF, robotics, images). For
  R1, R2 and R4, "music generation" covers any modality, and `music_domain` states which. The delivered labels follow
  this wording.
- **Decision**: Stance counted once per reason per work; works screened under two reasons appear once under each.
