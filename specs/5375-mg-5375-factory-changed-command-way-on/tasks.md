# Tasks: The factory names the true way on when the planned command line has changed

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/texts.md](contracts/texts.md)

**State**: the coordinator read the spec on 2026-12-30; its four mends are in. Tests come first in every phase. The branch waits for the owner's yes to the texts.

**Tests**: asked for by the acceptance; written and seen failing before the code.

## Phase 1: Setup

- [ ] T001 Get the owner's yes to the texts of `specs/5375-mg-5375-factory-changed-command-way-on/contracts/texts.md` before the branch joins, and a written check by an outside reader

## Phase 2: Foundational - which songs are surely unsent

- [ ] T002 Write `backlog.mg_5375.groups` in `tests/core_standalone/factory_unsent_check.cpp` with its line in CMake (FR-002):
  - each song is in exactly one of unsent, sent and uncertain; numbers are written as ranges
  - attempt 1 sent and attempt 2 surely refused: sent, never unsent; attempt 1 uncertain and attempt 2 refused: uncertain; both refused: unsent
  - a start without an end, a missing or unreadable record, a gap in the attempts, a folder that is no known attempt: uncertain
  - `events.log` missing, unreadable, with a cut-off last line, without the end of its last run, or without the line of an attempt: no song without a trace is unsent
  - `status.json` missing or unreadable: the same; a folder that was planned and never run: all unsent
  - another run holds the lock, or the lock or the claim can't be read: in use, no list, and nothing stays in the folder
- [ ] T003 Write the planted fault "judge by the last attempt only" as `specs/5375-mg-5375-factory-changed-command-way-on/planted-last-attempt-only.patch`; it isn't applied or built (SC-006)
- [ ] T004 Write the groups in `src/ai/factory/factory_guards.cpp`, and the list under the lock with the one text of the way on in `src/ai/factory/factory_watch.cpp`, with their declarations in `include/midigenesis/ai/factory.h` (FR-001, FR-002)

## Phase 3: User Story 1 - The pause says why and what helps (P1)

**Goal**: every text of the pause names the same reason and the same way on.

**Independent test**: change the command line after the approval; read the pause, the state and the next step.

- [ ] T005 [US1] Write mode `pause` (`backlog.mg_5375.pause`) in `tests/cli/factory/test_factory_way_on.cpp` with its line in `tests/cli/CMakeLists.txt`: exit 4, no start of the stand-in program, the texts of the contract, "2-3" as the unsent songs after song 1 was sent, nowhere the advice to approve again; then a rerun of the sent song 1 that is refused: song 1 isn't in the list; see it fail (FR-001, FR-002, SC-001)
- [ ] T006 [US1] Use the text at the end of a paused run and in the next step of `factory.argv_mismatch` in `src/ai/factory/factory_run.cpp`; shorten the refusal in `src/qt/factory_cli_route.cpp`; change the words that `tests/cli/factory/test_factory_plan_argv.cpp` expects (FR-001, FR-007)

## Phase 4: User Story 2 - The advice works and sends nothing twice (P1)

**Goal**: a person who follows the text pays for each song once.

**Independent test**: follow the text and count the starts of the stand-in program.

- [ ] T007 [US2] Write mode `advice` (`backlog.mg_5375.advice_followed`) in `tests/cli/factory/test_factory_way_on.cpp`: follow the printed message (plan the unsent songs with `factory plan --unsent-from` from the same pool), see that nothing is sent before the approval, approve and run; one start for each song in all (SC-002, SC-005)

## Phase 5: User Story 3 - The old folder names the true reason (P1)

**Goal**: run, rerun and plan in a folder whose command lines alone have changed say so.

**Independent test**: a folder with the check sums of an older version.

- [ ] T008 [US3] Write mode `old_folder` (`backlog.mg_5375.old_folder`) in `tests/cli/factory/test_factory_way_on.cpp`: run, rerun and plan give the third text, no file is changed, nothing is sent; another arm, another pool, and both changes together keep today's text and code; a live lock in the folder gives "in use" and no list; see it fail (FR-002, FR-003)
- [ ] T009 [US3] Compare without the command-line fields before `factory.mixed` in `src/ai/factory/factory_run.cpp` (FR-003)

## Phase 6: User Story 4 - A song that never started costs nothing (P2)

**Goal**: an attempt that surely never started counts 0, everything else as today.

**Independent test**: a limit, one refused song and one with an uncertain start.

- [ ] T010 [US4] Write mode `count` (`backlog.mg_5375.count`) in `tests/cli/factory/test_factory_way_on.cpp`: a refused song counts 0; with attempt 1 paid and attempt 2 refused the sum is the amount of attempt 1; an uncertain start, a missing record and an unreadable record count at the worst case; see it fail (FR-004, SC-003)
- [ ] T016 [US4] Write `startedAndFailed` in `tests/core_standalone/factory_unsent_check.cpp` and mode `failed` (`backlog.mg_5375.started_and_failed`) in `tests/cli/factory/test_factory_way_on.cpp`: a song that started and then failed stays off the list and counts at the worst case, also when the route can't tell; keep the planted fault of that kind as a patch; see it fail (FR-004, SC-007)
- [ ] T011 [US4] Write cost 0, settled and `sent` false for an attempt that surely never started, at the place of `heldBack` in `src/ai/factory/factory_run.cpp` (FR-004)

## Phase 7: User Story 5 - The person knows what the approval covers (P2)

**Goal**: the plan, the approval and the guide say it for both kinds of plan.

**Independent test**: plan and approve both kinds of song list.

- [ ] T012 [US5] Write mode `covers` (`backlog.mg_5375.covers`) in `tests/cli/factory/test_factory_way_on.cpp`: both lines in the output of plan and of approval; the check sums of the kept plans and an approval made before are unchanged and valid; see it fail (FR-005, FR-006, SC-004)
- [ ] T013 [US5] Write the line in `src/cli/factory_batch_cli.cpp` and the text W1 with the way on in `docs/cli/README.md` (FR-005)

## Phase 8: Polish

- [ ] T014 Run the tests of the quickstart and every existing test that counts starts of the stand-in program; keep the log with its sha256 (FR-006, FR-007, SC-005)
- [ ] T015 Have an independent reader follow each path to a start in `src/ai/factory/factory_run.cpp` and `src/qt/factory_cli_route.cpp` and confirm in writing that none was added (FR-007)

## Dependencies

T001 is needed for the join, not for the code. T002 and T003 before T004; T004 before T006 and T009. In each story the test comes before the code. T007 needs T006. T014 and T015 last.

## Parallel work

The modes of `tests/cli/factory/test_factory_way_on.cpp` are one file; the code tasks share `src/ai/factory/factory_run.cpp` and go one after the other.

## Strategy

First User Stories 1 to 3 together, because the text and the followed advice belong together. Then the count, then the line before the approval.
