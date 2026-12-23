# Tasks: A paid reply that could not be saved is never a finished song (MG-3930)

**Input**: Design documents from `specs/3930-mg-3930-factory-unsaved-reply-held/`

**Tests**: asked for by FR-012; the mock route and the stand-in program only.

## Phase 1: Setup

None: the feature extends existing files.

## Phase 2: Foundational

- [x] T001 The provider gives its last output from memory and says whether the file was stored in include/midigenesis/qt/claude_cli.h and src/qt/claude_cli_provider.cpp; the outcome of a send says that the stream was not stored in include/midigenesis/ai/factory.h (FR-004)

## Phase 3: User Story 1 - an unsaved song is held, its text is kept, the run stops (P1)

**Goal**: no lost text counts as a song and no money follows it. **Independent test**: a folder in place of one of the three files.

- [x] T002 [US1] Read turns and facts from memory in src/qt/factory_cli_route.cpp (FR-004)
- [x] T003 [US1] The list `unsaved` with the texts, the held cell, the kept state of a failed, refused or uncertain cell, and the stop before the next send with `factory.reply_unsaved` in src/ai/factory/factory_run.cpp (FR-001, FR-002, FR-003)
- [x] T004 [US1] Tests with the mock route: each file, the text and hash in the record, the counts and the envelope, two jobs, no later send of the cell in tests/core_standalone/factory_run_check.cpp (FR-001 to FR-003, FR-006, FR-012)
- [x] T005 [US1] Test with the stand-in: two replies whose stream file cannot be written are still joined from memory and held in tests/cli/factory/test_factory_cli_route.cpp (FR-004)

## Phase 4: User Story 2 - nothing can be written after the send (P1)

**Goal**: an uncertain attempt and no resend. **Independent test**: every write after the send fails.

- [x] T006 [US2] Test: uncertain, `factory.io`, exit code 5, the next run sends this cell no more in tests/core_standalone/factory_drills_check.cpp (part of it exists: extend it); change src/ai/factory/factory_run.cpp only if it fails (FR-005, FR-006)

## Phase 5: User Story 3 - an older folder is not opened (P2)

**Goal**: no half song in the studio. **Independent test**: a removed `joined.txt`, a changed `reply.txt`.

- [x] T007 [US3] Test the refusal and the named file in tests/core_standalone/factory_run_check.cpp, on the function that the studio uses; the messages in src/ai/factory/factory_cells.cpp (FR-007)

## Phase 6: User Story 4 - the answer is stored while it arrives (P2)

**Goal**: a long song can be followed and survives a crash. **Independent test**: the file is read while the stand-in pauses.

- [x] T008 [US4] Write the output while it arrives, try the whole file once more after a failure, and call back at each continuation in src/qt/claude_cli.cpp (FR-008, FR-009)
- [x] T009 [US4] The callback through the route in src/qt/factory_cli_route.cpp and the line in `events.log` in src/ai/factory/factory_run.cpp (FR-009)
- [x] T010 [US4] Tests: a line in the file before the end, same final bytes, a failure in the middle, one events line for each continuation, unchanged arguments in tests/qt/test_claude_cli_invoker.cpp and tests/cli/factory/test_factory_cli_route.cpp (FR-008 to FR-010, SC-005)

## Phase 7: Polish

- [x] T011 [P] The code, what the record holds and what to do in docs/cli/README.md (FR-011)
- [x] T012 Run the factory tests once against a planted build that ignores a failed save; they must fail (FR-012); then run every earlier factory test (SC-004)

## Dependencies

T001 → T002 → T003 → T004 → T005; T006 and T007 after T003; T008 → T009 → T010; T012 last. T011 at any time.

## Parallel example

T011 beside any other task. The rest shares two source files and goes in order.

## Implementation strategy

Stories 1 and 2 first (no lost money), then the live file.

## Phase 8: Convergence

- [x] T013 Stop with `factory.reply_unsaved` also when the cell met a model limit, so that no other arm of an interleave sends, in src/ai/factory/factory_run.cpp, with a test in tests/core_standalone/factory_interleave_check.cpp per FR-003 (contradicts)
- [x] T014 Say in contracts/unsaved-reply.md and docs/cli/README.md which limits keep their code and which a failed save replaces per FR-003 (partial)

## Phase 9: Convergence

- [x] T015 Correct the edge case on `reply-1.txt` and `reply-2.txt` in spec.md and the two checklist notes that rest on older wording (CHK001, CHK006): a failed save of one of them holds the cell per FR-001 (contradicts)

## Results

T012: a build with planted faults, among them one that ignores a failed save, failed core.factory_run ("the run stops before the next send" for reply.txt, joined.txt and stream.jsonl, and "two jobs: the other send is stored and the run stops"); log C:/GIT/MidiGenesis-tmp/drop-37b6567bed-logs/plants-ctest.log, patch plants-final.patch beside it; read by an independent reader on 2026-12-23. The earlier factory tests passed in the gate MG-1807/20261223T064613Z.
