# Specification Analysis Report: MG-1219

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Inconsistency | MEDIUM | spec Assumptions vs gap analysis C5 | The gap analysis asked for a `backend` index column; the spec keeps nine columns and separates the arm. | Kept as recorded divergence D-1219-1 (T006); reversible. |
| U1 | Underspecification | LOW | spec Edge Cases | "a provider name that already ends with `-cli`" cannot occur today (CLI needs `--provider claude`). | Kept as a guard; no task change. |
| C1 | Coverage | LOW | FR-006 fullsong | Fullsong parity depends on the CLI loop fake receiving the same scripted answers as the API tool loop. | Covered by the shared `--mock yes` script (research.md); test T004 asserts it. |

| Requirement | Task(s) |
|---|---|
| FR-001 | T002 |
| FR-002 | T001 |
| FR-003 | T004 (shared writer, proven by equal bytes) |
| FR-004 | T003 |
| FR-005 | T005 |
| FR-006 | T004 |
| FR-007 | T004 (fakes only) |
| SC-001..SC-004 | T004, T005 |

Constitution: aligned (mocks never count as evidence; historical API rows and hashes unchanged; core untouched).
Metrics: 7 FR + 4 SC, 6 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0, high 0.
Next: implement.
