# Tasks: Role-guarded, diverse lab shortlist (MG-2132)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lab-shortlist.md

## Phase 1: Foundational

- [ ] T001 Add `LabCandidate::rankClass` ("" | "drum_groove" | "drum_fill") and `LabReport::DeadZone`/`deadZones` to include/midigenesis/generators/discovery_lab.h

## Phase 2: User Story 1 - fills compete with fills (P1)

- [ ] T002 [US1] In src/generators/discovery_lab.cpp set rank classes when the cycle holds drum fills and drum grooves (fill = strategy id word `fill`/`fills`), rank each class with analysis::rankCandidates, and interleave the class rankings by rank (non-drum, drum_groove, drum_fill on a tie) when drawing the shortlist
- [ ] T003 [US1] Write `rankClass` in labReportJson only when set, in src/generators/discovery_lab.cpp

## Phase 3: User Story 2 - one strategy, one slot unless values differ (P1)

- [ ] T004 [US2] Skip a shortlist candidate whose strategy already holds a slot with equal metricValues (unknown equals unknown only) in src/generators/discovery_lab.cpp

## Phase 4: User Story 3 - dead zones (P2)

- [ ] T005 [US3] Collect dead zones (valid, same strategy, role, seed and fingerprint, params not all equal; low/high per differing parameter) and write JSON `deadZones` and a Markdown "Parameter dead zones" section only when present, in src/generators/discovery_lab.cpp

## Phase 5: Check, fixtures, registration

- [ ] T006 Add `lab_tool role-guard ROOT` to tests/tools/lab_tool.cpp: rerun committed cycles with fills and grooves, check classes, within-class ranks 1..n, interleave, same-strategy rule, c03 dead zone; refuse three planted reports
- [ ] T007 Register backlog.cap_0510b.ac01_role_guarded_diverse_shortlist in tests/catalog/CMakeLists.txt and add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it
- [ ] T008 Re-record the changed fixtures under tests/fixtures/lab/cycles (lab_tool write mode or the cycle runner), check reviews and tests/fixtures/lab/promoted.json, list the changed files
- [ ] T009 Build mg_core_tests and run backlog.cap_0510b, catalog.discovery_lab, catalog.discovery_lab_negative, catalog.lab_no_effect, catalog.lab_shortlist_classes and the other catalog.lab_* tests

## Dependencies

T001 -> T002..T005 (one file, in order) -> T006 -> T007 -> T008 -> T009. MVP = US1 + US2 (both P1).
