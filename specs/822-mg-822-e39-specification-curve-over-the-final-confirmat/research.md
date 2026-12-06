# Research: E39 (MG-822)

## R1. Which curve implementation
- Decision: stats.py `specification_curve` (MG-714, validated; Steegen et al. 2016, Simonsohn et al. 2020).
- Rationale: one validated implementation; E39 adds no second curve.

## R2. Dimension levels that differ from the frozen entry
- Decision: extend the validated table with `first_seed` and `cluster_percentile` (deviation D1).
- Rationale: the entry is frozen and governs; dropping levels would change the registered analysis.
- Alternatives: run only the existing levels (rejected: changes the registered design silently).

## R3. Incomputable specifications
- Decision: keep stats.py's rule (in the denominator, never agreeing).
- Rationale: conservative; a specification that cannot be computed never adds robustness.

## R4. Sources without a raw table
- Decision: `not_run` per primary with reason (deviation D2), listed in the result.
- Rationale: E39's exclusion rule; no imputation, no reconstruction from summaries.
