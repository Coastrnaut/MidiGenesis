# Analysis: MG-1326 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Ambiguity | MEDIUM | spec.md FR-004, tasks.md T004 | "Inside the job interval" left open whether a provider send during the queue wait counts as inside; T004 had a garbled rule | FR-004 and T004 now say: first send at or after the start mark, last answer at or before the end mark |
| C1 | Consistency | LOW | spec.md US1 | Scenario named `provider_ms`, the data model `provider_span_ms`/`provider_busy_ms` | Fixed during checklist review; re-checked here: spec, data model and contract use the same names |

Coverage: FR-001 T002/T003; FR-002 T003; FR-003 T003/T006; FR-004 T004; FR-005 T008; FR-006 T009/T010; FR-007 T003
("no other fields"); FR-008 T009 (`not_recorded`); FR-009 T005/T007/T010; FR-010 T003/T009; FR-011 T009. SC-001/SC-002
T005; SC-003/SC-004 T010; SC-005 T007. 11/11 requirements and 5/5 criteria covered.

Constitution: no conflict (C++, Qt-free, offline, injected clock, honest unknowns). No CRITICAL or HIGH findings.
Operator boundary: no task calls a provider or reads real runs; the paid-run client change is a named split.
Shared files are append-only; no sibling spec on disk names `job-timing`, `job_timing` or cap_0040.
