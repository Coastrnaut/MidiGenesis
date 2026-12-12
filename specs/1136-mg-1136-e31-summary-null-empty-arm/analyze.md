# Analysis report: MG-1136 (speckit-analyze, read-only pass recorded)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Inconsistency | LOW | spec.md Assumptions vs ledger note | Ledger note asks for `n` per mean and skipping a missing `evaluations`; spec defers both to keep byte identity (acceptance) | Keep; recorded in Clarifications and reported to the lead |
| U1 | Underspecification | LOW | tasks.md T007 | research.r7_equiv_e31 may be skipped ("Not Run") without the pinned CPython | Record the outcome in the report; adapt only if it runs and differs |

Coverage: FR-001 T002/T003; FR-002 T002/T003/T004; FR-003 T006; FR-004 T006; FR-005 T003 (no frozen file in the diff), T007; FR-006 T004/T005/T007. SC-001 T004; SC-002 T006; SC-003 T007.
Constitution: no conflict (Qt-free, offline, C++ tooling, frozen records untouched).
Metrics: 6 FR, 3 SC, 8 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0. Next: implement.
