# Research: Evidence C14-R1

- **Decision**: All three candidates are verified in the same way: identity via OpenAlex (IDs W2621854987,
  W4416815079; Caccia et al. resolved by arXiv 1811.02549 search) and Crossref for the GPEM DOI
  10.1007/s10710-017-9307-y; sha256 recomputed for the cached PDFs; locators read from text extracted with `pdftotext`.
  Planning pre-check: the three cached hashes (e37c4e28..., e31316d3..., a61c1385...) equal the candidates' values.
  **Rationale**: brief requires identity, hash and locator checks before a merge. **Alternatives**: trust the scout
  (rejected).
- **Decision**: MetaCompose → `links`, proposed direct, `music_domain: true`; limitation "conflict asserted by design,
  not measured". **Rationale**: it applies multiobjective selection to music-theory objectives in symbolic melody
  generation; review labels win later. **Alternatives**: indirect (would leave R1 with no direct candidate).
- **Decision**: Wu et al. 2026 → `links`, proposed direct, `music_domain: true`; combined-reward result in
  `counterevidence`. **Rationale**: single-objective coherence collapsed chord diversity in symbolic accompaniment, a
  per-output conflict between two musical objectives; the method dependence is conceded. **Alternatives**: `contrary`
  (rejected: its main finding supports the reason).
- **Decision**: Caccia et al. → `links`, indirect, `music_domain: false`, entailment marked set-level like Cideron.
  **Rationale**: a quality-diversity trade-off across sampler temperatures, text only. **Alternatives**: drop (kept so
  the reviewer can rule; it will likely be partial).
- **Decision**: No new search unless every direct candidate fails; then a no-direct trail of >= 6 queries across
  OpenAlex and Crossref/arXiv-via-OpenAlex tagged RP-090. **Rationale**: umbrella no-direct closure rule.
- **Decision**: X7 appears only as conceded counterevidence (median |rho| <= 0.22; median 8 of 10 nondominated).
  **Rationale**: lead instruction to state X7 honestly; repository experiments are never links.
