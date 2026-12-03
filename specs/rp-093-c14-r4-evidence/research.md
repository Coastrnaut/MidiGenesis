# Research: Evidence C14-R4

- **Decision**: Identity checks: Bussemaker et al. via Crossref 10.2514/6.2024-4401 and OpenAlex W4391949467, with a
  title and author match to arXiv 2504.08721 (posted 2025 as the author version; same study recorded once, published
  preferred); Shadbahr et al. via Crossref 10.1038/s43856-023-00356-z and OpenAlex W4387407668 (CC BY publisher PDF);
  Emmanuel et al. via Crossref 10.1186/s40537-021-00516-9 and OpenAlex W3170657538. Planning pre-check: all three cached
  hashes (7d0335f3..., eeb48e70..., c85b11a7...) equal the candidates' values. **Rationale**: brief's verification rules.
- **Decision**: Bussemaker et al. → `links`, indirect, entailment "the failed-evaluation policy changes multi-objective
  results". **Rationale**: only multi-objective case for R4; closest to Pareto selection. **Alternatives**: none.
- **Decision**: Shadbahr et al. → `links`, indirect, entailment limited to "how unknown values are filled changes
  downstream results and interpretation". **Rationale**: independent empirical support for the reason's premise.
- **Decision**: Emmanuel et al. → merged only if Sec "missingness mechanisms and deletion" yields a specific finding
  beyond Sterne et al. (for example inconsistent correlation matrices from pairwise deletion); else dropped as redundant.
  **Rationale**: secondary survey; avoid padding.
- **Decision**: Direct and contrary search (OpenAlex primary; Crossref second source): "missing metric values music
  generation evaluation", "missing objective values Pareto ranking", "imputation multi-objective selection",
  "failed evaluations evolutionary music", "missing data ranking candidates bias", contrary "imputation does not change
  ranking"; each logged with counts and tagged RP-093. **Rationale**: umbrella no-direct closure; "no contrary found"
  must rest on a logged search.
- **Decision**: No X experiment cited (none tested unknown values).
