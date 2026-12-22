# Analysis: MG-2118 (2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | research.md R1, spec Edge Cases, FR-001 | Same-key overlaps were "shared" in research but "kept" in the spec | Spec, plan, data model and tasks: such notes are reported `dropped` (sameKeyOverlaps), with a test case |
| C1 | Coverage | LOW | contracts/export-items.md | dropAudibility(`tuning_gap`) had no task | T007 states that the default branch already gives `audible` |
| U1 | Underspecification | LOW | tasks.md header | The touched regex `backlog\.mg1266` matched no test | Replaced with `cli\.r6_export_report` (core.musicxml_dynamics is covered by `core\.`) |

Coverage: FR-001 T005-T009; FR-002 T010-T013; FR-003 T002-T004; FR-004 T002-T004; FR-005 T014-T015; FR-006 T001, T008, T012;
FR-007 T016. 7/7 FRs and 5/5 SCs are covered. Constitution: no conflict (Qt-free core, offline, intended byte changes named).
0 critical, 0 high, 1 medium and 2 low, all fixed.
