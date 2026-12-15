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
- [x] T007 Run the tests (run deferred to the final test run) _[ran: backlog.mg_3551.ac01_names_are_plain_for_ai, backlog.mg_3551.ac02_sent_requests_are_plain Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Dependencies

T001 before all others.

## Phase 5: Convergence

- [X] T008 Replace secrets in section names before they are cut, in summarizeForCritic in src/ai/ai.cpp, with a check in tests/core_standalone/plain_names_check.cpp per FR-003 (partial)
- [X] T009 Check in tests/core_standalone/plain_names_check.cpp that a withheld track name stays withheld per FR-005 (partial)

## Phase 6: User Story 3 (P1): what is really sent is plain

**Goal**: names, keys, roman numerals and chord names from a file are plain in each request that leaves the program, and answers find their track.

**Independent test**: build each request for a song with tricky names and look at its exact text.

- [X] T010 [US3] Write tests/core_standalone/sent_names_check.cpp with the cases of contracts/sent-names.md, the exact text of the region request, the
  default instruction, the role task and the tools' answers, and an answer for one of two equal names; register
  backlog.mg_3551.ac02_sent_requests_are_plain in tests/orchestration/CMakeLists.txt (FR-006 to FR-010, SC-003, SC-004)
- [X] T011 [US3] Add SentTrackNames and plainValue in include/midigenesis/ai/sent_names.h and src/ai/consent/sent_names.cpp: "a plain name as it is; else
  `<cleaned, cut> #<track id>`, at most 64 bytes" (FR-007, FR-008)
- [X] T012 [US3] Give the filter for withheld names the cleaned form too, in src/ai/consent/privacy.cpp (FR-010)
- [X] T013 [US3] Build the default instruction from action, bars and roles in src/orchestration/contextual_actions.cpp (FR-006)
- [X] T014 [US3] Send the names in src/orchestration/region_instructions.cpp (scope, notes, chord names, key; in the readable scope text also left-out tracks and locked sections and chords) through T011 (FR-007, FR-009)
- [X] T015 [US3] The same in src/orchestration/roles/role_context.cpp and src/orchestration/context_compression.cpp (FR-007, FR-009)
- [X] T016 [US3] The same in src/orchestration/song_tools.cpp, with the track an assistant asks for read back (FR-007, FR-008)
- [X] T017 [US3] Turn the track an answer names into the track of the song in src/orchestration/result_ingestion.cpp, before its checks, for region and role answers; the limit of 64
  bytes for a name in an answer stays (FR-008)
- [X] T018 [US3] The same for the tools for outside assistants: src/mcp/resources.cpp and the tools in src/mcp/tools that show or take a track name, with
  backlog.mg_3551.ac03_mcp_names_are_plain in tests/mcp (FR-007, FR-008)
- [X] T019 [US3] Keys and roman numerals on one line in src/ai/ai.cpp and src/ai/consent (FR-007)

## Phase 7: Checks of part 2

- [X] T020 Compile the touched libraries, programs and tests, warnings as errors
- [x] T021 Run the tests (run deferred to the final test run) _[ran: backlog.mg_3551.ac01_names_are_plain_for_ai, backlog.mg_3551.ac02_sent_requests_are_plain, backlog.mg_3551.ac03_mcp_names_are_plain Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

T011 before T012 and T014 to T018; T010 is written first. T013 and T019 stand alone.

## Phase 8: Finding taken over from MG-1518 (lead, 2026-12-13)

The tools for outside assistants that compile a plan or change one region do not pass on the note that VOICING now shapes the chords
(`mgl.compile.voicing_heard`, `mgl.tx.voicing_region`). The program, the command line and the workbench show it. The answers of these tools
have fixed forms, so a new field changes their recorded versions.

- [X] T022 [US3] Pass the notes on in the answers of the compile and region tools in src/mcp/tools, with a new version of their recorded form and a
  case in tests/core_standalone/mcp_sent_names_check.cpp (MG-1518 FR-007, FR-008)

## Phase 9: Convergence

- [X] T023 Compare the requests of a plain song and of a song whose names come out the same once they are cleaned, letter for letter, in tests/core_standalone/sent_names_check.cpp per FR-009 (partial)
- [X] T024 Pass the notes on in generator.apply and evolve.search too, which also make bars again (rhythm.apply is for drums only, which have no chords), in src/mcp/tools, with a case in tests/core_standalone/mcp_sent_names_check.cpp per MG-1518 FR-007 (partial)

Ticked 2026-12-14: T010, T011, T012, T013, T014, T015, T016, T017, T018, T019, T020, T022, T023, T024 are compiled (build b41 of f1f8c27c2, exit 0), not run. The tasks that run tests stay open.
