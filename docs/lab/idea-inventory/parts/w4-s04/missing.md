# w4-s04 missing and partly-done ideas (docs/lab/paper/evidence/literature/C04.json, pin f91f77541)

## Roles versus one agent (study design)
- R-IDEA-20400 (missing): no arm runs one agent through the same role partition at the same token cap, for Claude and Qwen; C04's claim rests on this untested contrast. Duplicates R-IDEA-7421/7689/12012/7355.
- R-IDEA-20408 (missing): no design or entry splits decomposable per-track drafting (roles) from tightly coupled harmony-melody fit (one agent); the literature predicts role benefit only for the first.
- R-IDEA-20403 (missing): no audit of which role profiles can veto or hold proposals; a gating reviewer cut feedback and recovery in the cited study. Duplicates R-IDEA-7422.

## Coordination between parts (measures)
- R-IDEA-20401 (partly done): onset alignment exists, but the shuffled-pairing reference and a pitch-range overlap measure between parts are missing, so "multitrack coordination" stays undefined in the product.
- R-IDEA-20409 (partly done): section-level presence and final-cadence checks exist; a bar-located blank-bar finding per track is missing.

## Edits and merges
- R-IDEA-20405 (partly done): locks, declared scopes and stale refusal exist; missing are recorded dependencies per proposal and a semantic clash check (part written against old harmony), with acceptance of stale proposals whose dependencies did not change. Duplicates R-IDEA-7806/7499.

## Critics
- R-IDEA-20406 (partly done): deterministic findings and planted-fault recall exist; no arm switches LLM commentary off at equal budget to show whether the critic adds anything.
- R-IDEA-20407 (partly done): providers are chosen per role, but nothing warns when critic and generator share a model family, and runs do not record both families.
