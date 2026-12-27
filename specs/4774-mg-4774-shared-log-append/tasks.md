# Tasks: Two programs never lose a line in a shared log

**Input**: Design documents from `specs/4774-mg-4774-shared-log-append/`

**Tests**: required, with plants (plan.md, Plants).

## Phase 1: Setup

- [ ] T001 Register `core.shared_log` (program `shared_log_check`, own work folder) in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add `appendRecordLine` and `recordLockName` in `include/midigenesis/core/record_append.h` and `src/core/record_append.cpp` (FR-003 to FR-006, contract)

## Phase 3: User Story 1 - Two programs write at the same time (P1)

**Goal**: no line is lost. **Independent test**: 8 programs, 200 lines each, no lock of their own.

- [ ] T003 [US1] Test in `tests/core_standalone/shared_log_check.cpp`: `race_plain`, 8 programs with `appendDurable`, 1600 whole lines, each once (SC-001)
- [ ] T004 [US1] Test in `tests/core_standalone/shared_log_check.cpp`: `race_step`, 8 programs with the shared step; `faults`, every injected fault gives its code (FR-002)
- [ ] T005 [US1] Test in `tests/core_standalone/shared_log_check.cpp`: `consent`, two programs confirm imported songs, all confirmations readable
- [ ] T022 [US1] Test in `tests/core_standalone/shared_log_check.cpp`: `api_calls`, two programs send 25 requests each through the real Claude API route with a mock; 50 open and 50 closing lines in `calls.jsonl`, all whole (FR-001)
- [ ] T006 [US1] Append access only in `src/platform/platform_windows.cpp`; comment in `include/midigenesis/core/platform.h` (FR-001)
- [ ] T007 [US1] Move the writers to the shared step: `src/ai/consent/send_rights.cpp`, `src/gui/api_verb_transport.cpp`, `src/gui/cli_verb_transport.cpp`, `src/qt/cli_studio_route.cpp` (FR-007, FR-012)

## Phase 4: User Story 2 - The line after a cut-off line stays readable (P1)

**Goal**: only the half line is unreadable. **Independent test**: half a line, then a new one.

- [ ] T008 [US2] Test in `tests/core_standalone/shared_log_check.cpp`: `half_line` (bytes before unchanged, new line whole, normal bytes as before), `locked` (a held lock refuses with `io.lock_timeout`; a killed holder's lock is free), `unreadable`
- [ ] T009 [US2] Test in `tests/workspace/experiment/revision_store_check.cpp`: half line, then a selection stopped after the switch; recovery rolls that one back
- [ ] T010 [US2] Move the journal of selected versions to the shared step in `src/workspace/revision_store.cpp` (FR-007)
- [ ] T011 [US2] Let `src/ai/provider/call_identity.cpp` use the shared step, lock name, numbers and messages unchanged (FR-008)

## Phase 5: User Story 3 - A check and its line belong together (P2)

**Goal**: one correction per title. **Independent test**: two programs, two corrections.

- [ ] T012 [US3] Test in `tests/core_standalone/shared_log_check.cpp`: `race_check`, 20 races for one place in a log, exactly one line; a refused check and an empty text write nothing (FR-005, SC-003)
- [ ] T013 [US3] Test in `tests/workspace/experiment/revision_store_check.cpp`: two threads record different corrections for one title at once, 20 times; one stays
- [ ] T014 [US3] Check inside the shared step in `recordCorrection`, `src/workspace/revision_store.cpp` (FR-011)

## Phase 6: Findings of the outside reader

- [ ] T018 [US3] Count a last line without a line end: `readRecordLines` in `include/midigenesis/core/record_append.h` and `src/core/record_append.cpp`, used in `src/workspace/revision_store.cpp`; test in `tests/workspace/experiment/revision_store_check.cpp` cuts a stored correction at every byte (B1, FR-003, FR-011)
- [ ] T019 [US2] Keep the log of usage starts on its own append (the usage log: T023) in `src/qt/cli_studio_route.cpp` (B2, FR-007)
- [ ] T020 [US1] Tell the person when a call record is lost: `callRecordLost` in `include/midigenesis/qt/cli_studio_route.h`, sentence in `src/gui/cli_verb_transport.cpp`; test `aLostCallRecordIsTold` in `tests/gui/test_claude_cli_other_model.cpp` (B3, FR-013)
- [ ] T021 [US2] A half-line test for each writer: `tests/gui/test_claude_cli_other_model.cpp`, `tests/qt/test_claude_cli_studio_route.cpp`, `tests/gui/test_verb_reply_kept.cpp`; a confirmation with a held lock in `tests/core_standalone/shared_log_check.cpp`; plants P5 (whole last line not counted) and P6 (call and refusal records with the old append)

## Phase 7: Findings of the second reader (research)

- [ ] T023 [US2] The usage log through the shared step, at most 2 s, and without a wait for the line about a failed write, in `src/qt/cli_studio_route.cpp`; test `usageLogAfterACutOffLine` in `tests/qt/test_claude_cli_usage_reader.cpp` (FR-007)
- [ ] T024 [US2] The readers of the Claude Code call record go on after a damaged line and name it: `src/workspace/private_present.cpp`, `src/cli/studio/studio_proof_d.cpp`; tests in `tests/gui/test_private_marks_panel.cpp` and `tests/cli/proof_d_record.cmake` (FR-014, SC-002)
- [ ] T025 [US1] A confirmation waits at most 2 s in the window and 10 s elsewhere; nothing is sent and the person is told: `include/midigenesis/ai/send_rights.h`, `src/ai/consent/send_rights.cpp` and its four callers in `src/gui/`; tests in `tests/ai/send_rights_check.cpp` and `tests/gui/test_send_rights.cpp` (`recordInUseSendsNothing`); plant P8 (FR-004)

## Phase 8: Polish

- [ ] T015 Mode `bench` in `tests/core_standalone/shared_log_check.cpp`; measure before and after; note the numbers in `specs/4774-mg-4774-shared-log-append/research.md` (SC-004)
- [ ] T016 Plants P1 to P7 of plan.md in `C:/GIT/MidiGenesis-tmp/w-4774/plants/`; each turns its tests red; logs kept there
- [ ] T017 Run the tests of `specs/4774-mg-4774-shared-log-append/quickstart.md` and the Claude Code route and transport tests; name the product caller of each new function

## Dependencies

T001 and T002 first. US1 (T003 to T007), US2 (T008 to T011) and US3 (T012 to T014) need T002 only. T018 to T021 after them, then T023 to T025. T015 to T017 last. The branch joins only together with MG-4776. One new test file, so no task runs in parallel.

## Implementation Strategy

US1 and US2 together are the smallest useful result. US3 gives MG-4775 and MG-4776 their base.
