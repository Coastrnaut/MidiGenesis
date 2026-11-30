# Research: MG-286 Comparative benchmark

## Arm mapping
- Decision: A0 round-1 prompt -> plan -> `composeSong`; A2 plan -> MGL (migration 0 -> 1) -> MGL compiler; A1 = A2 +
  offline critique-guided refinement; A3 = direct preset request + the same refinement.
- Rationale: uses only existing engines; each arm differs from its preregistered reference in the stated component.
- Alternatives: evolution campaigns (MG-282) as A1 (rejected: much larger budget, harder to match).

## Matched budgets
- Decision: equal proposal budget (24) and seed for A1 and A3; evaluations reported for every arm (A0/A2 = 1).
- Rationale: MG-281 ablation design (equal proposals, same acceptance rule).

## Statistics
- Decision: reuse `mg::stats` (S114 Wilcoxon, S116 Kerby, S115 Efron, Holm stated explicitly).
- Tuning-set results are exploratory development results; the confirmatory analysis is on the holdout (owner-run).

## Real-model arms
- Decision: blocked (no owner consent, credentials or budget). Local LLM through LM Studio needs an owner-enabled local
  endpoint; Claude needs consent, key and budget (MG-167..181). Mock providers are protocol tests only.

## Holdout
- Decision: hash-before-parse loader; normal mode refuses holdout sets; final-evaluation mode only with the frozen
  commitment. Never run here.

## Sources
- S114, S115, S116 (registered in MG-285); S032, S041 (evaluation context, register); no new source.
