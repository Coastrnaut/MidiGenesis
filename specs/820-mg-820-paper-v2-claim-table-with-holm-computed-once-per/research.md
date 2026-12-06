# Research: Paper v2 claim table with Holm computed once per family

## R1 Holm implementation

- Decision: call `stats.holm` (scripts/experiments/stats.py), once per family and once at round level.
- Rationale: FR-008 one stats package; it already treats None as not run with p = 1 and keeps m = len(cells)
  (Holm 1979, Scand. J. Statist. 6:65-70: step-down adjusted p = max over earlier steps of min(1, (m-k+1) p_(k))).
- Alternatives: a second implementation in evidence.py (rejected: two Holms can drift); statsmodels (rejected: not
  stdlib, not the pinned package).

## R2 What "once" means in code

- Decision: one Holm call per family on the final member list read from the frozen experiments file, never on the
  members that ran; the test counts calls by wrapping `stats.holm`.
- Rationale: R3 of the frozen rules; recomputing over the subset that ran would let m change as entries finish.
- Alternatives: incremental per-entry adjustment (rejected: flips recorded decisions).

## R3 Threshold of the rule

- Decision: parse `holm_p < X` / `holm_p <= X` from the support predicate, default 0.05; rule holds = outcome support and
  adjusted p below X.
- Rationale: R1 of the frozen rules evaluates the predicate on the adjusted p; the effect part was evaluated on raw data
  by the runner and recorded as the outcome.
- Alternatives: re-evaluating effect expressions (rejected: the runner records raw values only; re-evaluation would
  duplicate the runner and risk disagreement).

## R4 Before status

- Decision: inventory column (e) (`software-missing`, `experiment-missing`, `both`, `none`, `literature-only`).
- Rationale: the inventory is the frozen round-start state and has no other per-reason status.
- Alternatives: the paper's Table 1 statuses (rejected: docs/lab/paper/ is research-owned and the paper stays pinned).

## R5 Determinism

- Decision: JSON sorted keys, indent 2, LF; floats written by `json` (shortest repr); Markdown from the JSON only.
- Rationale: byte-identical double writes (US1-4, US4-2).
