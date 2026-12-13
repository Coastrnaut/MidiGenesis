# Tasks: names from files are plain names for the AI

**Input**: design documents in `specs/3551-mg-3551-names-plain-for-ai/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Foundation

- [X] T001 Move the cleaning to include/midigenesis/core/text.h and use it for the title in src/midi/song_open.cpp (FR-001, FR-002)

## Phase 2: User Story 1 (P1)

- [X] T002 [US1] Add nameForProvider and use it in src/ai/consent/privacy.cpp and src/ai/consent/context_scope.cpp (FR-001, FR-003, FR-005)
- [X] T003 [US1] Clean the names in summarizeForCritic in src/ai/ai.cpp (FR-001)
- [X] T004 [US1] Write tests/core_standalone/plain_names_check.cpp and register backlog.mg_3551.ac01_names_are_plain_for_ai in tests/orchestration/CMakeLists.txt (SC-001)

## Phase 3: User Story 2 (P1)

- [X] T005 [US2] Check the notes, the plain names and the unchanged song in the same test (FR-004, SC-002)

## Phase 4: Checks

- [X] T006 Compile the touched libraries and tests, warnings as errors
- [ ] T007 Run the tests (run deferred to the final test run)

## Dependencies

T001 before all others.

## Phase 5: Convergence

- [X] T008 Replace secrets in section names before they are cut, in summarizeForCritic in src/ai/ai.cpp, with a check in tests/core_standalone/plain_names_check.cpp per FR-003 (partial)
- [X] T009 Check in tests/core_standalone/plain_names_check.cpp that a withheld track name stays withheld per FR-005 (partial)
