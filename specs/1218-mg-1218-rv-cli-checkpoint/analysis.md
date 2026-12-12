# Specification Analysis Report: MG-1218

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Assumption | MEDIUM | spec Assumptions | Replay rebuilds staged state by re-running the recorded calls; this relies on deterministic handlers over the same snapshot. | Kept; the request hash includes the snapshot-bearing prompt, so a changed snapshot diverges instead of replaying. |
| U1 | Underspecification | LOW | spec US1 scenario 1 | "the result equals the first run's" is checked on the loops' saved texts and the window outcomes, not on wall time or ids. | Test compares window counts and loop texts. |
| C1 | Coverage | LOW | gap analysis C4 "resolve decides" | `resolve` is API-only (MG-1215 refuses `--backend cli`); for CLI the decision is a new attempt. | Stated in Clarifications. |

| Requirement | Task(s) |
|---|---|
| FR-001..FR-004 | T001, T003 |
| FR-005 | (unchanged replay) T006 |
| FR-006 | T005 |
| FR-007 | T001, T002 |
| FR-008 | T004 |
| SC-001, SC-002 | T006 |

Constitution: aligned (no automatic resend of uncertain requests; durable per-unit checkpoint).
Metrics: 8 FR + 2 SC, 7 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0, high 0.
Next: implement.
