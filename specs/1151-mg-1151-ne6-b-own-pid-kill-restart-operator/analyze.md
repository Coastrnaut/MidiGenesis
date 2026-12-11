# Analyze report: MG-1151 (2026-12-10)

Inputs: spec.md, plan.md, tasks.md, research.md, data-model.md, contracts/ne6-restart.md, constitution 2.3.0.

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| D1 | Constitution V | HIGH | contracts/ne6-restart.md, tasks T019 | The test skips in a quiet window; a skipped run could be mistaken for a pass | Fixed: contract and T019 state a skip is never a pass; the recording gate must show a real run |
| C1 | Underspecification | HIGH | data-model Q field list, research R5, T002 | Per-arm Q count names were invented; the scan would miss the real sealed-record names | Fixed: names come from MG-1134's sealed cell record, invented defaults only if it defines none |
| E1 | Coverage | MEDIUM | tasks T020, SC-005 | Regression set named only `core.budget_*` for MG-1079 | Fixed: MG-1079's named tests listed |
| F1 | Inconsistency | MEDIUM | spec US3 AS1 vs FR-007 | AS1 omitted per-arm Q counts | Fixed: AS1 names them |
| F2 | Inconsistency | LOW | plan Dependencies vs tasks | US3 code is independent but its tasks follow US2 because they share the test script | Kept; noted in tasks Dependencies |
| B1 | Measurability | LOW | SC-002 "100% of runs" | One decoy case per run; "100%" means every execution of case 6 | Kept |
| U1 | Dependency | MEDIUM | plan Structure, T001 | Driver file names depend on MG-1150 (plan in progress in parallel) | Kept: T001 divergence note |
| U2 | Dependency | MEDIUM | research R3 | Whether MG-1079's journal API already holds an OS lock is not yet known | Kept: the lock file is written either way; OS lock stays the authority if present |

Coverage: FR-001 T005-T007,T010; FR-002 T006-T007,T011; FR-003 T012,T015; FR-004 T013-T014; FR-005 T012,T015;
FR-006 T017; FR-007 T002-T003,T016,T018; FR-008 T009,T019; SC-001 T012; SC-002 T009; SC-003 T016; SC-004 T012;
SC-005 T008,T020. 13/13 covered (100%). Unmapped tasks: none (T001, T021, T022 are setup/polish).

Metrics: 8 FR + 5 SC; 22 tasks; 0 CRITICAL; 2 HIGH (both resolved); 4 MEDIUM (2 resolved, 2 kept); 2 LOW kept.
