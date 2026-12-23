# Tasks: Role change report with changed bars, author and accept state (MG-3018)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-change-report.md, quickstart.md
**Tests**: requested by the spec (FR-008): one check program with an oracle and three planted wrong reports.

## Phase 1: Setup

- [X] T001 Declare `RoleChange` (role "non-empty", author optional "absent or empty = not_recorded", acceptState optional "pending, accepted, partial, declined; absent = not_recorded", patch), `changedBars`, `roleChangesFromJson` and `roleChangeReport` in include/midigenesis/orchestration/role_change_report.h

## Phase 2: Foundational

- [X] T002 Implement `roleChangesFromJson` (refusals orch.change_report.malformed, .role, .accept_state, .patch via notePatchFromJson) in src/orchestration/role_change_report.cpp

## Phase 3: User Story 1 - changed bars (P1)

- [X] T003 [US1] Implement `changedBars` and the per-change tracks (add bar and track; removed and modified base note bar and base track; new start bar of a moved note; meter via tickToBar; 1-based, sorted, unique) and the role grouping with the union of bars in src/orchestration/role_change_report.cpp
- [X] T004 [US1] Oracle fixtures for US1-1..5 (3/4 then 4/4 song, add, remove, velocity edit, move, two changes of one role) in tests/core_standalone/role_change_report_check.cpp

## Phase 4: User Story 2 - author and accept state (P1)

- [X] T005 [US2] Report author and accept state per change with not_recorded for missing ones, the text lines, and the unknown-note refusal orch.change_report.unknown_note in src/orchestration/role_change_report.cpp
- [X] T006 [US2] Fixtures for the four authors and states, a stored change without author or accept state, an unknown accept state, an unknown note id, an empty change, and the base song unchanged (SC-004), in tests/core_standalone/role_change_report_check.cpp

## Phase 5: User Story 3 - wrong reports rejected (P1)

- [X] T007 [US3] Planted new_position_only, author_dropped and all_accepted, judged by the same oracle, printing `caught planted: <name>`, in tests/core_standalone/role_change_report_check.cpp

## Phase 6: Polish

- [X] T008 Register `orchestration.role_change_report` in tests/core/CMakeLists.txt and add the sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T009 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for `mg.role_change_report/1` (check mode: 0 defects)
- [X] T010 Build mg_core_tests and run `^orchestration\.role_change_report$` plus `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003 -> T004; T005 -> T006; T007 after T004-T006; T008 -> T009 -> T010. One test file: no [P].

## Implementation strategy

MVP = US1 (T001-T004); US2 and US3 complete the acceptance.
