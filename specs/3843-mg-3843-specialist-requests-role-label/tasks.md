# Tasks: Generation specialists' requests carry their role label (MG-3843)

**Input**: Design documents from `specs/3843-mg-3843-specialist-requests-role-label/`
**Tests**: requested by the spec (AC-1, SC-001..004).

## Phase 1: Setup

- [X] T001 Register the new check `core.mg3843_specialist_role_label` (driver `mg_core_tests`, program `specialist_role_label_check`, PASS_REGULAR_EXPRESSION "mg3843_specialist_role_label_check: OK") in tests/ai_song_flow.cmake

## Phase 2: Foundational

- [X] T002 Set the output provenance role to the specialist role (role label 0..32 printable characters, equal to the role name) once `runSpecialist` knows the role is a specialist, before the commentary request, in src/orchestration/specialists/specialist_stage.cpp

## Phase 3: User Story 1 - Every specialist request names its role (P1)

**Independent test**: the check's label, ledger and summary cases.

- [X] T003 [US1] Write the label case: each of the five specialists through `runSpecialist` with a recording mock; every request has `role == R`, 0 empty labels, in tests/core_standalone/specialist_role_label_check.cpp
- [X] T004 [US1] Write the record case: the same through `ws::PersistentBudgetProvider` on an in-memory song; an attempt record with role R exists for each R, in tests/core_standalone/specialist_role_label_check.cpp
- [X] T005 [US1] Write the summary case: a session with a label-only cutting mock on `bass_specialist`; the role run summary says "bass: truncated, fallback used", in tests/core_standalone/specialist_role_label_check.cpp
- [X] T006 [US1] Write the byte-identity case: `ai::requestHash` of each labelled request equals the hash of the same request with its label cleared, and the offline run (no provider) sends nothing, in tests/core_standalone/specialist_role_label_check.cpp

## Phase 4: User Story 2 - A missing label is caught (P2)

- [X] T007 [US2] Plant one request with an empty label into the recorded list; the label check reports exactly 1 unlabelled request, in tests/core_standalone/specialist_role_label_check.cpp

## Phase 5: Polish

- [X] T008 Build `mg_core_tests` and run `^core\.(mg3843_specialist_role_label|role_run_report|r6_role_request_journalled)$` plus `^governance\.(interface_index|r6_test_honesty)$`; add the honesty reason entry if the governance check asks for one (tests/r6/end_user_paths/honesty-reasons.json)
- [X] T009 Add the new test name to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops it (checked: core.* tests of ai_song_flow.cmake are not dropped by the core filter; no row needed)

## Dependencies

T001, T002 before T003..T007; T008 after all; T009 after T008. US2 uses the US1 recorder.

## Parallel opportunities

None worth splitting: one source line and one test file.

## Implementation strategy

MVP is T002 + T003; then the rest of the check in one file.
