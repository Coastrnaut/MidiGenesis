# Research decisions: RP-149

- **Decision**: OpenAlex `search=` on works, `per-page=10`, pages 1-2 (20 hits/query); Crossref `query.bibliographic`,
  rows 15, for the queries marked (X). **Rationale**: brief caps per-page at 10 and requires >=15 screened per query.
  **Alternatives**: Semantic Scholar (blocked), arXiv API (not allowed; arXiv reached via OpenAlex).
- **Decision**: stance judged by title/abstract against the reason text; included works then read in full text.
  **Rationale**: screening at title/abstract level is standard; verification needs full text. **Alternatives**: full
  text for all (infeasible at ~800 rows).
- **Decision**: prefer surveys, benchmarks with many models/tasks and empirical studies of many systems over single
  demonstrations. **Rationale**: brief says representativeness matters more than drama.
- **Decision**: directness: budget, provider, retry and stop-reason mechanisms count as direct only if tested in LLM
  agents/applications; OS/distributed-systems/HCI evidence is indirect; music_domain true only for music generation.
- **Decision**: Phase 2 reads C12.json, review-round2-*.json, review-round3-C12.json (if present), argument-nodes/C12.md
  and the C12 section of counterarguments.md only after the opposing case is drafted in scratch.
