# Research: Evidence C14-R3

- **Decision**: Identity checks: Kulesza and Taskar via Crossref 10.1561/2200000044 and OpenAlex W2138779671 (arXiv
  1207.6083 author version read; the candidate notes the DOI was not cross-checked, so Crossref is required); Neumann
  et al. via Crossref 10.1145/3321707.3321796 and OpenAlex W2901187833 (arXiv 1811.06804 v1 read). Planning pre-check:
  both cached hashes (b71738b8..., e489fec5...) equal the candidates' values.
  **Rationale**: brief's verification rules. **Alternatives**: trust the scout (rejected).
- **Decision**: Kulesza and Taskar → `links`, indirect, entailment limited to redundancy suppression (set repulsion
  beats a lead baseline; no quality-only top-k baseline, gains over MMR small). **Rationale**: supports the "instead of
  near-copies" half of the reason. **Alternatives**: contrary or drop (rejected: the finding supports the reason).
- **Decision**: Neumann et al. → `links`, indirect, entailment "indicator-based selection spreads acceptable solutions
  over a feature space". **Rationale**: closest independent analogue of per-region elitism. **Alternatives**: none.
- **Decision**: Direct search query families (OpenAlex primary; Crossref and arXiv-via-OpenAlex second source):
  "MAP-Elites music", "quality diversity symbolic music generation", "novelty search melody", "diversity selection
  MIDI generation", "determinantal point process music generation", "illumination algorithm composition"; each logged
  with returned/examined counts and tagged RP-092; near-misses (sound synthesis, audio) screened as indirect.
  **Rationale**: umbrella no-direct closure (>= 6 queries, >= 2 sources).
- **Decision**: Author independence check against Mouret, Clune, Pugh, Soros and Stanley before calling a new link
  independent. **Rationale**: round-2 review flagged overlap.
- **Decision**: X7 only as a scope statement (Pareto vs one score; filter untested).
