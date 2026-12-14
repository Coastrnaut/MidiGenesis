# Specification Analysis Report: MG-3573 (2026-12-14)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| C1 | Coverage | MEDIUM | spec Edge Cases (option value out of range), tasks T007 | No task states that commitChartEdit refuses text whose re-read has new problems | Implement in T007: a re-read with more problems than the base text, or a build stop, refuses with chart.project.problems / the build code; nothing is saved |
| R1 | Risk | LOW | plan, tasks T010 | The protection runs in the shared commit path | Only scores carrying `mgchart.writer` are inspected (FR-011); no existing song has it |
| C2 | Coverage | LOW | spec FR-006 (locks) | No test of a locked chart track refusing an edit | Covered by the unchanged service lock check; accept |

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001, FR-002 | T002, T003, T004 |
| FR-003 | T002, T004 |
| FR-004 | T005, T008 |
| FR-005 | T006, T008 |
| FR-006 | T007 |
| FR-007, FR-008 | T008 |
| FR-009, FR-010, FR-011 | T009, T010, T011 |
| FR-012 | all (no provider code) |
| SC-001..SC-004 | T008, T011 |

Constitution: no conflict. Metrics: 12 FR + 4 SC, 13 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.
Next: implement, folding C1 into T007.
