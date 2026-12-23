# Tasks: Joining a continued song never drops a section (MG-4199)

**Input**: Design documents from `specs/4199-mg-4199-join-never-drops-a-section/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/join-outcomes.md

**Tests**: the ledger row asks for a planted fault, so tests are part of the work.

**A box is ticked only when a test result or a read record shows the task; reading the code is not enough.** The code of T003 and T007 was
written before this list.

## Phase 1: Setup

- [ ] T001 Bind MG-4199 to this folder when its ledger row exists (lead), .autonomy/ledger.json

## Phase 2: Foundational

None. Both join functions already use one search for repeated lines.

## Phase 3: User Story 1 - A repeated section is never taken for a mistake (P1)

**Goal**: a `SECTION` line among the lines that come again holds the song.

**Independent Test**: core.factory_run with the form Verse, Chorus, Verse, Chorus.

- [ ] T002 [US1] Test: the form cut between its pairs is held, with and without the line break at the cut, with and without `allow_continuation`, and the note says "the same section played a second time", tests/core_standalone/factory_run_check.cpp
- [ ] T003 [US1] Hold the song when a `SECTION` line is among the lines that come again, src/ai/factory/factory_join.cpp
- [ ] T004 [US1] Planted fault: without the `SECTION` question T002 fails; then put the lines back, src/ai/factory/factory_join.cpp
- [ ] T005 [US1] Test: a cut inside a section line after a whole section line is held; `SECTION A` alone (under 12 characters) is no repeat and both lines stay, tests/core_standalone/factory_run_check.cpp
- [ ] T017 [US1] Test through the runner: after the hold every reply is still stored as it came, one request was sent, and accepting the join gives the song with both pairs, tests/core_standalone/factory_run_check.cpp

## Phase 4: User Story 2 - Real repeats are still joined (P1)

**Goal**: nothing changes for repeats without a section line.

**Independent Test**: the join cases of MG-3912 in core.factory_run pass unchanged.

- [ ] T006 [US2] Run core.factory_run with the join cases of MG-3912 FR-028 unchanged, tests/core_standalone/factory_run_check.cpp

## Phase 5: User Story 3 - A song that starts over is used alone (P1)

**Goal**: a last reply that writes the whole answer again is the song.

**Independent Test**: an invented first part and a complete second text in core.factory_run.

- [ ] T007 [US3] Take the restart alone, before repeated lines are looked for, but not when the earlier replies hold a `CHART` line and no `SONG` line, src/ai/factory/factory_join.cpp
- [ ] T008 [US3] Tests: restart taken alone; held without `END OF SONG`; another first line is no restart; `CHART` above `SONG`; a cut between `CHART` and `SONG` joins; a whole song after comments only is used alone, tests/core_standalone/factory_run_check.cpp
- [ ] T009 [US3] Record a restart in a run without `allow_continuation`: `restart.set_aside` holds "the numbers of the earlier replies, counted from 1", src/ai/factory/factory_run.cpp
- [ ] T010 [US3] Test of T009 through the runner: `reply.txt` is the last reply, the record names the earlier one, tests/core_standalone/factory_run_check.cpp

## Phase 6: User Story 4 - Songs made before are looked at (P2)

**Goal**: a list by run and cell; no file changes.

**Independent Test**: the list in research.md R5.

- [ ] T011 [P] [US4] Read the attempt records outside f200 for removed section lines, without writing, and state the counts, specs/4199-mg-4199-join-never-drops-a-section/research.md
- [ ] T012 [P] [US4] State research's result for f200, specs/4199-mg-4199-join-never-drops-a-section/research.md

## Phase 7: Polish

- [ ] T013 [P] Describe the hold and the restart in docs/cli/README.md
- [ ] T014 [P] Amend MG-3912 FR-028, specs/3912-mg-3912-factory-reply-truncated/amendments/002.md
- [ ] T015 Damage test on the final build: 0 undamaged cuts give another song; write the counts into tests/core_standalone/factory_seam_damage_check.cpp
- [ ] T016 Run the product guards with `ctest --preset agent-ninja-product`, tests/gate_scope.cmake

## Dependencies & Execution Order

- T002 before T003 before T004. T007 before T008. T009 before T010.
- User Stories 1 and 3 touch the same source file and are done one after the other. User Story 4 depends on nothing.
- T015 and T016 come last, on one build.

## Parallel Example

T011, T012, T013 and T014 touch different files.

## Implementation Strategy

User Story 1 stops the loss and can be used alone. User Story 3 must come with it, because otherwise a real restart would be held.
