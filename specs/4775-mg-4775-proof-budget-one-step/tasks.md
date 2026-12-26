# Tasks: The last proof send can't be taken twice, and a cut-off line doesn't stop all proof sends

**Input**: Design documents from `specs/4775-mg-4775-proof-budget-one-step/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/proof-budget.md, quickstart.md

**Tests**: asked for in the task; each story has its tests first.

## Phase 1: Setup

- [ ] T001 Build on MG-4774: `include/midigenesis/core/record_append.h` with `appendRecordLine` and `readRecordLines` is on the branch

## Phase 2: Foundational

- [ ] T002 Add `ProofBudgetRow.cutOff`, `ProofUse` and `proofUse` in `include/midigenesis/ai/cli_send_guard.h` and `src/ai/cli_send_guard.cpp`; a cut-off line is "one send of every proof, one in the total" (FR-003, FR-011)
- [ ] T003 Add `proofSpentRefusal` in `src/ai/cli_send_guard.cpp` and use it in `decideSend`, `proofUse` in `callsLeft` (FR-002, FR-011)

## Phase 3: User Story 1 - Two windows can't both take the last send (P1)

**Goal**: check and booking are one step. **Independent test**: `proof_race` in `core.shared_log`.

- [ ] T004 [P] [US1] Test: 20 races of 6 programs, ten for a share and ten for the total, in `tests/core_standalone/shared_log_check.cpp` (SC-001)
- [ ] T005 [P] [US1] Test: the booking refuses a spent share, a spent total and a missing record, in `tests/core_standalone/cli_send_guard_check.cpp` (FR-001, FR-002)
- [ ] T025 [US1] Test: another window takes the last send at every look at the clock during a send, also between the check and the booking; one of the two starts, never both, in `tests/qt/test_claude_cli_studio_route.cpp` (`lastProofSendTakenDuringThisSend`; FR-001, FR-002)
- [ ] T006 [US1] `appendProofBudgetRow` reads, checks and appends inside `appendRecordLine`, in `src/ai/proof_budget.cpp` and `include/midigenesis/ai/proof_budget.h` (FR-001, FR-002, FR-005, FR-009)
- [ ] T007 [US1] The route gives `cli.proof.budget_spent` or `cli.proof.budget_unknown` with the reason, before the start and before the call is counted, in `src/qt/cli_studio_route.cpp` (FR-002)

## Phase 4: User Story 2 - A cut-off line counts as a used send and doesn't stop the rest (P1)

**Goal**: half a line is one used send, for good. **Independent test**: the cut at every byte in `core.cli_send_guard`.

- [ ] T008 [P] [US2] Test: a booking cut at every byte, empty bytes, the next booking and the read after it, in `tests/core_standalone/cli_send_guard_check.cpp` (SC-002, SC-004, FR-003 to FR-005)
- [ ] T009 [P] [US2] Test: preview number, send and bytes with a cut-off line, in `tests/qt/test_claude_cli_studio_route.cpp` (User Story 2)
- [ ] T010 [P] [US2] Test: the proof D report with a cut-off line, in `tests/cli/proof_d_record.cmake` (FR-010)
- [ ] T011 [US2] `readProofBudget` tells "a proper start of a booking line, or only empty bytes" from damage, in `src/ai/proof_budget.cpp` (FR-003, FR-004)
- [ ] T012 [US2] Count and name cut-off lines in `src/cli/studio/studio_proof_d.cpp`; `budget_cut_off_lines` only when it isn't 0 (FR-010)

## Phase 5: User Story 3 - Other damage refuses and says what to do (P2)

**Goal**: the person knows the file, the line and the way out. **Independent test**: a foreign line in the record.

- [ ] T013 [P] [US3] Test: five kinds of damage name their line, in `tests/core_standalone/cli_send_guard_check.cpp` (SC-003)
- [ ] T014 [P] [US3] Test: no send, the message, and sends without a proof run, in `tests/qt/test_claude_cli_studio_route.cpp`; the preview text in `tests/gui/test_cli_send_preview.cpp` (FR-006, FR-007)
- [ ] T015 [US3] The message in `src/ai/proof_budget.cpp`; `SendFacts::proofRecordProblem` in `src/ai/cli_send_guard.cpp` and `src/qt/cli_studio_route.cpp` (FR-006)
- [ ] T016 [US3] The preview shows "not known" and why, in `include/midigenesis/qt/cli_studio_route.h` and `src/gui/cli_send_preview.cpp` (FR-007)

## Phase 6: User Story 4 - Deleting the record gives no sends back (P1)

**Goal**: a record that was made is never made anew. **Independent test**: delete the record, none, choose again: refused.

- [ ] T021 [P] [US4] Test: deleted record, older copy, whole record put back, damaged count, record of an older version, first time, in `tests/core_standalone/cli_send_guard_check.cpp` (SC-005, FR-008)
- [ ] T022 [P] [US4] Test: older copy and deleted record through the settings, with a restart and without the count file, in `tests/qt/test_claude_cli_studio_route.cpp` (SC-005)
- [ ] T023 [US4] `countedRows`, `noteRows` and their use in `readProofBudget`, `initProofBudget` and `appendProofBudgetRow`, in `src/ai/proof_budget.cpp`: "The highest N counts" (FR-008)
- [ ] T024 [US4] `proofCountFile` and the refusal in `setSettings`, in `src/qt/cli_studio_route.cpp` (FR-008)
- [ ] T025 [US4] `setSettings` logs a cap change only after the proof run was accepted, in `src/qt/cli_studio_route.cpp`; test in `tests/qt/test_claude_cli_studio_route.cpp` (FR-008)

## Phase 7: Polish and proof

- [ ] T017 Build and run the tests of quickstart.md; name the logs in the report
- [ ] T018 Run the plants P1 to P6 of plan.md; each named test must turn red
- [ ] T019 Look through the change for any way to raise, reset or give back a send in `src/ai/proof_budget.cpp` and `src/qt/cli_studio_route.cpp` (FR-008)
- [ ] T020 List the new wording of research.md R5 for the owner in the report

## Dependencies

T001, then T002 and T003, then the stories. US1 and US2 change the same source file and run one after the other; US3 needs T011; US4 needs T006. Phase 7 comes last.

## Parallel example

T004, T009, T010 and the preview test of T014 touch different files.

## Implementation strategy

US1 alone already keeps the limit. US2 ends the endless block. US3 explains the rest. US4 closes the reset.
