# Research: MG-255 Generator discovery lab

## Decision 1: Generate-and-test over declared parameter spaces

- **Decision**: Deterministic enumeration (strategy x parameter sample x seed) within a budget, then measurement and ranking.
- **Rationale**: Generate-and-test with explicit evaluation is the classic algorithmic-composition loop surveyed in S043 and S051; the functional taxonomy (S044) frames strategies as interchangeable generators of one function. Enumeration keeps cycles reproducible and bounded; no learning or model is involved (active-scope rule).
- **Alternatives**: evolutionary search (exists in MG-279/280 for compositions; unnecessary for small budgets), random search without defaults (loses the reference point of declared defaults).

## Decision 2: Targets as bands, ranking by Pareto fronts

- **Decision**: Explicit bands or MG-273 calibrated bands as `Target` objectives; MG-274 Pareto ranking (S111 crowding) with unknowns incomparable.
- **Rationale**: Bands avoid a maximise-everything objective and keep the claim to "inside / outside a stated band"; reuse of MG-273/274 keeps one definition of fit.

## Decision 3: Diversity via the MG-253 descriptor

- **Decision**: Shortlist skips candidates within 0.20 (near-duplicate threshold) of an already chosen one.
- **Rationale**: Same structural descriptor and threshold already validated in MG-253 (intra/inter-set distances after S032).

## Decision 4: Review and promotion as data, isolated

- **Decision**: Promotion only via a review file naming shortlisted candidates of a successful cycle; output is an isolated JSON file that no product path reads implicitly.
- **Rationale**: Constitution III (generated or experimental material never loaded automatically) and VI (no invented approvals). S063 motivates reporting what a system does for creators rather than proxy quality claims.

## Decision 5: "Claude-assisted" is authorship provenance only

- **Decision**: The `author` field records how a brief was drafted; the lab never calls a model. Committed briefs say "implementing agent, offline".
- **Rationale**: Offline default; provider use belongs to the transport layer with consent (out of this feature's scope).

## Sources

No new register entries. Cited: S043, S044, S051 (method lineage), S063 (claims discipline), S111 (via MG-274),
S032 (via MG-253). `feature_map` for MG-255 already lists S043, S044, S051, S054, S063.
