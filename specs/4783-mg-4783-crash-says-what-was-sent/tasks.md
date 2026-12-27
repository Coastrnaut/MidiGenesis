# Tasks: After a crash the studio says what an AI run sent (MG-4783)

**Input**: Design documents from `/specs/4783-mg-4783-crash-says-what-was-sent/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/session-tab-text.md

**Tests**: requested. A plant is a patch outside the repository that puts a fault back; the named test must turn red. A task that names a log stays open
until that log exists.

## Phase 1: Setup

- [x] T001 Confirm the base holds MG-4749's record of every paid request (`cfg.recorder` in src/gui/composer_session.cpp)

## Phase 2: Foundational

- [x] T002 Add the list of every recorded loop with a prefix, an unreadable tool-loop record being an error, in src/workspace/durable_tool_loop.cpp and include/midigenesis/workspace/durable_tool_loop.h (FR-001, FR-004)
- [x] T003 Add the send count of one run in src/orchestration/durable_role_loops.cpp and include/midigenesis/orchestration/durable_role_loops.h (FR-001, FR-003)
- [x] T004 Store the optional field `requests` (`recorded`, `free`, otherwise absent) in the resume record, and keep the record for a paid run from the brief, in src/gui/composer_session.cpp and src/gui/composer_session.h (FR-002, FR-004, FR-005)

## Phase 3: User Story 1 - The person learns that requests went out before the crash (Priority: P1) 🎯 MVP

**Goal**: the counts are named. **Independent Test**: end the studio during a request and after an answer; open the song; read the Session tab.

- [x] T005 [P] [US1] Extend tests/core_standalone/role_loop_resume_check.cpp: one answered and one lost, replaced generations, another run (FR-001, FR-003)
- [x] T006 [US1] Add the killed-studio test with requestOnItsWay, afterAnAnswer, restoredSession, songChangedSince and startedFromABrief in tests/gui/test_mg4783_crash_says_sent.cpp and register it in tests/qt/CMakeLists.txt (FR-003, FR-005, FR-006, FR-007)
- [x] T007 [US1] Build the sentence and use it in both status lines of restoreFromWorkspace in src/gui/composer_session.cpp (FR-003, FR-005, FR-006)

## Phase 4: User Story 2 - "Nothing was sent" stays, where it is true (Priority: P1)

**Goal**: no false warning. **Independent Test**: end the studio before the first request; open the song.

- [x] T008 [US2] Add beforeTheFirstRequest in tests/gui/test_mg4783_crash_says_sent.cpp and a refusal before the request in tests/core_standalone/role_loop_resume_check.cpp (FR-002)
- [x] T009 [US2] Keep today's text for an offline session and a run without a send in src/gui/composer_session.cpp (FR-002, FR-006)

## Phase 5: User Story 3 - What can't be known is said to be unknown (Priority: P2)

**Goal**: no guess. **Independent Test**: damage a record, or take the field away; open the song.

- [x] T010 [US3] Add recordsUnreadable and earlierVersion in tests/gui/test_mg4783_crash_says_sent.cpp and the unreadable record in tests/core_standalone/role_loop_resume_check.cpp (FR-004)
- [x] T011 [P] [US3] Check the text of a run with a model that does not charge in tests/gui/test_composer_resume_run.cpp (FR-008)
- [x] T012 [US3] Add the sentences for unreadable, incomplete and free-model records in src/gui/composer_session.cpp (FR-004, FR-008)

- [x] T016 [US3] Name the run in both status lines and say what it sent when the saved session can't be read, in src/gui/composer_session.cpp, with savedSessionUnreadable in tests/gui/test_mg4783_crash_says_sent.cpp (FR-009)
- [x] T017 [US3] Add olderProgramReadsTheRecord in tests/gui/test_mg4783_crash_says_sent.cpp (FR-010)

- [x] T018 [US1] Call answered requests charged, count the others apart and leave them out at 0, in src/gui/composer_session.cpp, with the kill between an answer and the next request (afterAnAnswer) and the whole texts in tests/gui/test_mg4783_crash_says_sent.cpp (FR-003)
- [x] T019 [US3] Promise "not sent again" for complete records only, in every line that offers Resume, in src/gui/composer_session.cpp, with the whole text in earlierVersion and the field after another kind of model in anotherKindOfModel (FR-011)
- [x] T020 [US1] Refuse the start of a paid run, and end one that goes on after a decision, when its record can't be stored, in src/gui/composer_session.cpp and src/gui/composer_session.h, with startNotStored, goingOnNotStored and afterThePlanDecision in tests/gui/test_mg4783_crash_says_sent.cpp (FR-012)

- [x] T021 [US1] Merge MG-4765 and keep its one check for a resume without its model, with the text of ruling 344, in src/gui/composer_session.cpp, with resumeWithoutConnection in tests/gui/test_mg4783_crash_says_sent.cpp and the two texts in tests/gui/test_mg4765_resume_model.cpp (FR-013)
- [x] T022 [US1] Call answers charged only when every model of the run was reached through the Claude API, and say of requests without an answer that they may have been sent, in src/gui/composer_session.cpp, with claudeAnswersAreCharged in tests/gui/test_mg4783_crash_says_sent.cpp (FR-003)
- [x] T023 [US3] Name a run record that can't be read and keep it until a new one is stored, in src/gui/composer_session.cpp and src/gui/composer_session.h, with runRecordUnreadable in tests/gui/test_mg4783_crash_says_sent.cpp (FR-014)
- [x] T024 [US3] Keep a run record for a run of a free model in the Session tab, in src/gui/composer_session.cpp, with freeRunOfTheSessionTab in tests/gui/test_mg4783_crash_says_sent.cpp (FR-015, FR-008)
- [x] T025 [US2] Say "nothing was sent" and the reason for an interrupted run without Resume, in src/gui/composer_session.cpp, with briefBeforeTheFirstRequest in tests/gui/test_mg4783_crash_says_sent.cpp (FR-002, FR-005)
- [x] T026 [US3] Treat a send record that names no loop as unreadable in src/workspace/durable_tool_loop.cpp, with its case in tests/core_standalone/role_loop_resume_check.cpp, and promise nothing about answers while records can't be read, with the second round of recordsUnreadable in tests/gui/test_mg4783_crash_says_sent.cpp (FR-004, FR-011)

- [x] T027 [US3] Refuse a new paid run while the run record can't be read, and keep that record, in src/gui/composer_session.cpp and src/gui/composer_session.h, with damagedRecordKept in tests/gui/test_mg4783_crash_says_sent.cpp (FR-014, FR-016)
- [x] T028 [US1] Don't go on with a resumed run of a model that does not charge when its record can't be stored, in src/gui/composer_session.cpp, with freeResumeNotStored in tests/gui/test_mg4783_crash_says_sent.cpp (FR-012)
- [x] T029 [US3] Promise "not sent again without asking you" in every line that offers Resume, in src/gui/composer_session.cpp, with the whole texts in tests/gui/test_mg4783_crash_says_sent.cpp (FR-011)
- [x] T030 [US3] Refuse a new paid run while a send record in the song can't be read, in src/gui/composer_session.cpp, with sendRecordsUnreadableAtStart in tests/gui/test_mg4783_crash_says_sent.cpp (FR-016)
- [x] T031 [US3] Refuse a new run of a free model over a run record that can't be read, and check it in the AI song flow before a plan is asked for, in src/gui/composer_session.cpp and src/gui/ai_song_flow.cpp, with damagedRecordKept in tests/gui/test_mg4783_crash_says_sent.cpp and planNotAskedOverADamagedRecord in tests/gui/test_mg4765_resume_model.cpp (FR-016)

## Phase 6: Polish & Cross-Cutting Concerns

- [x] T013 [P] Add one sentence to "Interrupted work" in docs/guides/ai-composer.md
- [x] T014 Build mg_core_tests and mg_studio_tests from tests/qt/CMakeLists.txt and tests/CMakeLists.txt; run the tests of quickstart.md green (log)
- [x] T015 Apply each plant of C:/GIT/MidiGenesis-tmp/w-4783/plants/ and of plants-4765/ beside it (4783-*.patch) to src/gui/composer_session.cpp, src/orchestration/durable_role_loops.cpp or src/workspace/durable_tool_loop.cpp; the named test turns red, and green without it (log per plant). Not among them: `4783-promise-with-unreadable-records`, which takes out only the second of two guards that read the same records, so nobody sees a difference; `4783-offer-with-unreadable-records` (the first guard) and `4783-promise-and-offer-with-unreadable-records` (both) in plants-g9/ take its place

## Dependencies & Execution Order

T001, then T002 → T003 → T004. The stories follow in order, because T007, T009 and T012 edit the same function. T021 to T030 come after T020. T014 needs all code; T015 needs T014.

### Parallel Opportunities

T005, T011 and T013 touch files of their own.

## Implementation Strategy

US1 alone removes the false statement. US2 keeps the true one, US3 covers damaged and older records. They join together.
