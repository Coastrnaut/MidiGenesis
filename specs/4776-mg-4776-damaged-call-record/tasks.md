# Tasks: A damaged line in the record of paid requests is named, and nothing is sent twice because of it

**Input**: Design documents from `specs/4776-mg-4776-damaged-call-record/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/damaged-call-record.md, quickstart.md

**Tests**: asked for in the task; each story has its tests first.

## Phase 1: Setup

- [ ] T001 Build on MG-4716 (`openCallsOf`, `reopenNoticeText` in `include/midigenesis/ai/api_verb_route.h`) and MG-4774 (`include/midigenesis/core/record_append.h`); merge the final commit of MG-4716 when it is there

## Phase 2: Foundational

- [ ] T002 `readCalls` in `src/ai/api_verb_route.cpp`: a record has "schema `mg.studio_api_call/1`, `event` one of open, close, resend, answer (MG-4803), `call` a whole number"; a later schema number or another event word is "written by a newer version"; "anything else" is damaged; both are kept with their numbers; `openCallsOf`, `nextCallNumber`, `resendRefusal` and `openCalls` use it (FR-001, FR-007, FR-013)

## Phase 3: User Story 1 - The person is told that a request may be missing (P1)

**Goal**: no damaged line is passed over. **Independent test**: half a line in a record; read notice and status line.

- [ ] T003 [US1] Test: the texts for one, two, three and seven lines, and the unchanged notice without damage, in case `reopen_notice_text` of `tests/ai/budget/api_verb_route_check.cpp` (SC-002, SC-005, FR-002, FR-011)
- [ ] T004 [P] [US1] Test: the status line alone and beside a count in `tests/gui/test_api_verb_route.cpp` (FR-003)
- [ ] T005 [US1] `OpenCallsRead::damagedLines` ("numbers of the damaged lines, from 1, in order") and `damagedLinesText` in `include/midigenesis/ai/api_verb_route.h` and `src/ai/api_verb_route.cpp`; `reopenNoticeText` uses it (FR-002, FR-011)
- [ ] T006 [US1] The status line in `src/gui/mainwindow.cpp` (FR-003)
- [ ] T016 [US1] Test and code: `OpenCallsRead::newerLines` and `newerLinesText`, in the notice, the status line and `resendRefusal` (`route.api.resend_record_newer`), and MG-4803's answer line as a normal record, in `src/ai/api_verb_route.cpp`, `src/gui/mainwindow.cpp`, `tests/ai/budget/api_verb_route_check.cpp` and `tests/gui/test_api_verb_route.cpp` (FR-013)

## Phase 4: User Story 2 - A damaged line never lets a request go twice (P1)

**Goal**: one key, one resend. **Independent test**: a resend line cut at every character.

- [ ] T007 [US2] Test: every cut, the damaged open line, damage before the open line, an unknown event, two open lines in one damaged line, another window with the same key, in case `damaged_record` of `tests/ai/budget/api_verb_route_check.cpp` (SC-001, FR-004, FR-005)
- [ ] T008 [US2] `resendRefusal` with `route.api.resend_record_damaged`, as in the table of data-model.md, in `src/ai/api_verb_route.cpp` (FR-004)
- [ ] T009 [US2] The resend line is appended with the check repeated inside; a refusal settles the reservation as not sent, in `src/ai/api_verb_route.cpp` (FR-005)

## Phase 5: User Story 3 - Later records stay readable (P1)

**Goal**: one fault damages one line. **Independent test**: send after half a line.

- [ ] T010 [US3] Test: the next records can be read, the half line is unchanged, the number isn't taken twice, reading writes nothing, no other window gets in before the open line is written, in case `damaged_record` of `tests/ai/budget/api_verb_route_check.cpp` (SC-003, SC-004, FR-006, FR-008, FR-012)
- [ ] T017 [US3] Test: two programs send 25 requests each at the same time through the real route with a mock; 50 different numbers, in case `api_calls` of `tests/core_standalone/shared_log_check.cpp` (FR-008)
- [ ] T011 [US3] All three appends through `appendRecordLine`, `callNumberIn` in `nextCallNumber`, and the cost limit lock held until the open line is written, in `src/ai/api_verb_route.cpp` (FR-006, FR-008, FR-009)

- [ ] T018 [US3] Test and code: a record that can't be read, of this song and of another one, refuses a new send with `route.api.record_unreadable`; nothing reserved; in case `damaged_record` of `tests/ai/budget/api_verb_route_check.cpp` and `nextCallNumber` in `src/ai/api_verb_route.cpp` (FR-014)
- [ ] T019 [US3] The refusal names the song and the file and says what the person can do; each send keeps the song's title in `song.json`: `src/ai/api_verb_route.cpp`, `src/gui/api_verb_transport.cpp`, callers `src/gui/ai_verb_panel.cpp` and `src/gui/brief_editor.cpp`; tests in `tests/ai/budget/api_verb_route_check.cpp` and `tests/gui/test_api_verb_route.cpp` (FR-014)
- [ ] T020 [US3] The kept title goes with the records, isn't in an archive or backup, and is never key-like: `src/ai/api_verb_route.cpp`, `src/gui/transcript_controls.cpp`, `src/gui/mainwindow.cpp`; tests in `tests/ai/budget/api_verb_route_check.cpp` and `tests/gui/test_mg4207_session_record.cpp` (FR-015)
- [ ] T021 [US4] A missing record stops the song's sends and is named in the notice and the status line; the record is made before the first reservation: `src/ai/api_verb_route.cpp`, `src/gui/mainwindow.cpp`; test in `tests/ai/budget/api_verb_route_check.cpp` (FR-016, SC-008)

## Phase 6: Polish and proof

- [ ] T012 Build and run the tests of quickstart.md; the case `limit_lock_scope` of MG-4716 stays green (FR-009, SC-006); name the logs in the report
- [ ] T013 Run the plants P1 to P7 of plan.md; the test must turn red at the named place
- [ ] T014 Search `src` for callers of `ApiVerbRoute::resend`: none in the product (FR-010, SC-007); find the product caller of each new function
- [ ] T015 List the new wording of contracts/damaged-call-record.md for the owner in the report

## Dependencies

T001, T002, then the stories. All stories change `src/ai/api_verb_route.cpp`, so they run one after the other. Phase 6 comes last.

## Parallel example

T004 can be written beside T003: another file.

## Implementation strategy

US1 ends the silence. US2 must be there before any button offers a resend. US3 keeps the damage to one line.

## Phase 7: Convergence

Joint /speckit-converge run with MG-4716 on 94211d72a5, after the independent reader's judge-4716-4776.md. Repairs already
built, each with its log, for the second reader.

- [ ] T022 Refuse a send while the record is empty and the record of its costs is damaged or can't be read, with its own sentence (owner's list) per FR-016, ruling 451, US4/AC6 (contradicts; built in 3a9cc1ed9e; test record_empty_cut_line; plant N2)
- [ ] T023 Say in FR-015 when the kept title goes (at once with the deletion of the AI exchanges; for a deleted or moved record at the next Claude API send of any other song) per FR-015 (partial; spec text e7da700319)
- [ ] T024 Check a resend against the record of the song's costs: refuse an answered, charged, rate-limited or not-sent call (route.api.resend_not_uncertain) and an unreadable cost record (route.api.resend_record_damaged) per FR-004, US2/AC5 (partial; built in 1c4629b09f; test keyed_resend_answered in backlog.cap_0078.ac01_allow_keyed_resend_only_idempotency; plant N5)
- [ ] T025 Cut plants P1-P7 to the current lines and run each through ctest, red with its own failure per T013 (partial; Q1-Q7 in plants-run.log and plants-summary.md; Q6 re-cut after a build failure)
- [ ] T026 Replace the old damaged-lines sentence in MG-4716's spec edge case and contract with this feature's sentences per CHK008 (partial; 38635e6e27)
