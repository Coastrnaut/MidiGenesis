# Tasks: The factory names the true way on when the planned command line has changed

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/texts.md](contracts/texts.md)

**State**: not started. T001 comes before every other task.

**Tests**: asked for by the acceptance; written and seen failing before the code.

## Phase 1: Setup

- [ ] T001 Get the coordinator's reading of `specs/5375-mg-5375-factory-changed-command-way-on/spec.md` with an answer to the first two clarifications, and the owner's yes to the texts of `specs/5375-mg-5375-factory-changed-command-way-on/contracts/texts.md`

## Phase 2: Foundational

- [ ] T002 Write a core test for the groups in `tests/unit/`: each song is in exactly one of unsent, sent and uncertain; a recorded start without an end, a missing record and an unreadable record are "uncertain"; numbers are written as ranges (FR-002)
- [ ] T003 Write the list of the groups and the one text of the way on in `src/ai/factory/factory_run.cpp` and its header (FR-001, FR-002)

## Phase 3: User Story 1 - The pause says why and what helps (P1)

**Goal**: every text of the pause names the same reason and the same way on.

**Independent test**: change the command line after the approval; read the pause, the state and the next step.

- [ ] T004 [US1] Write `backlog.mg_5375.pause` in `tests/cli/` with its line in `tests/cli/CMakeLists.txt`: exit 4, no start of the stand-in program, the texts of the contract, "2-3" as the unsent songs, an uncertain song apart, and nowhere the advice to approve again; with a stand-in program whose help lacks an option, the text that names the option and advises no new plan; see it fail (FR-001, FR-002, FR-008, SC-001)
- [ ] T005 [US1] Use the text in `src/qt/factory_cli_route.cpp` and in the next step of `factory.argv_mismatch` in `src/ai/factory/factory_run.cpp`, and tell the two causes apart (FR-001, FR-007, FR-008)

## Phase 4: User Story 2 - The advice works and sends nothing twice (P1)

**Goal**: a person who follows the text pays for each song once.

**Independent test**: follow the text and count the starts of the stand-in program.

- [ ] T006 [US2] Write `backlog.mg_5375.advice_followed` in `tests/cli/` with its line in `tests/cli/CMakeLists.txt`: take the numbers from the printed message, make the pool, plan, see that nothing is sent before the approval, approve and run; one start for each song in all (SC-002, SC-005)

## Phase 5: User Story 3 - The old folder names the true reason (P1)

**Goal**: run, rerun and plan in a folder whose command lines alone have changed say so.

**Independent test**: a folder with the check sums of an older version.

- [ ] T007 [US3] Write `backlog.mg_5375.old_folder` in `tests/cli/` with its line in `tests/cli/CMakeLists.txt`: run, rerun and plan give the third text, no file is changed, nothing is sent; another arm, another pool, and both changes together keep today's text and code; see it fail (FR-003)
- [ ] T008 [US3] Compare without the command-line fields before `factory.mixed` in `src/ai/factory/factory_run.cpp` (FR-003)

## Phase 6: User Story 4 - A song that never started costs nothing (P2)

**Goal**: a sure refusal counts 0, everything else as today.

**Independent test**: a limit, one refused song and one with an uncertain start.

- [ ] T009 [US4] Write `backlog.mg_5375.count` in `tests/cli/` with its line in `tests/cli/CMakeLists.txt`: the refused song counts 0; an uncertain start, a missing record and an unreadable record count at the worst case; see it fail (FR-004, SC-003)
- [ ] T010 [US4] Write cost 0 and settled for a song that surely never started, at the place of `heldBack` in `src/ai/factory/factory_run.cpp` (FR-004)

## Phase 7: User Story 5 - The person knows what the approval covers (P2)

**Goal**: the plan, the approval and the guide say it for both kinds of plan.

**Independent test**: plan and approve both kinds of song list.

- [ ] T011 [US5] Write `backlog.mg_5375.covers` in `tests/cli/` with its line in `tests/cli/CMakeLists.txt`: both lines in the output of plan and of approval; the check sums of the kept plans and an approval made before are unchanged and valid; see it fail (FR-005, FR-006, SC-004)
- [ ] T012 [US5] Write the line in `src/cli/factory_batch_cli.cpp` and the text W1 with the way on in `docs/cli/README.md` (FR-005)

## Phase 8: Polish

- [ ] T013 Run the tests of the quickstart and every existing test that counts starts of the stand-in program; keep the log with its sha256 (FR-006, FR-007, SC-005)
- [ ] T014 Have an independent reader follow each path to a start in `src/ai/factory/factory_run.cpp` and `src/qt/factory_cli_route.cpp` and confirm in writing that none was added (FR-007)

## Dependencies

T001 before all. T002 before T003; T003 before T005 and T008. In each story the test comes before the code. T006 needs T005. T013 and T014 last.

## Parallel work

T004, T007, T009 and T011 may be written together, but share `tests/cli/CMakeLists.txt`; the code tasks share `src/ai/factory/factory_run.cpp` and go one after the other.

## Strategy

First User Stories 1 to 3 together, because the text and the followed advice belong together. Then the count, then the line before the approval.
