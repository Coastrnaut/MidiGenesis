# Tasks: Joining a continued song never drops a section (MG-4199)

**Input**: Design documents from `specs/4199-mg-4199-join-never-drops-a-section/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/join-outcomes.md

**Tests**: the ledger row asks for a planted fault, so tests are part of the work.

**A box is ticked only when a test result or a read record shows the task; reading the code is not enough.** The code of T003 and T007 was
written before this list.

## Phase 1: Setup

- [X] T001 Bind MG-4199 to this folder when its ledger row exists (lead), .autonomy/ledger.json

## Phase 2: Foundational

None. Both join functions already use one search for repeated lines.

## Phase 3: User Story 1 - A repeated section is never taken for a mistake (P1)

**Goal**: a `SECTION` line among the lines that come again holds the song.

**Independent Test**: core.factory_run with the form Verse, Chorus, Verse, Chorus.

- [X] T002 [US1] Test: the form cut between its pairs is held, with and without the line break at the cut, with and without `allow_continuation`, and the note says "the same section played a second time", tests/core_standalone/factory_run_check.cpp
- [X] T003 [US1] Hold the song when a `SECTION` line is among the lines that come again, src/ai/factory/factory_join.cpp
- [X] T004 [US1] Planted fault: without the `SECTION` question T002 fails; then put the lines back, src/ai/factory/factory_join.cpp
- [X] T005 [US1] Test: a cut inside a section line after a whole section line is held; `SECTION A` alone (under 12 characters) is no repeat and both lines stay, tests/core_standalone/factory_run_check.cpp
- [X] T017 [US1] Test through the runner: after the hold every reply is still stored as it came, one request was sent, and accepting the join gives the song with both pairs, tests/core_standalone/factory_run_check.cpp

## Phase 4: User Story 2 - Real repeats are still joined (P1)

**Goal**: nothing changes for repeats without a section line.

**Independent Test**: the join cases of MG-3912 in core.factory_run pass unchanged.

- [X] T006 [US2] Run core.factory_run with the join cases of MG-3912 FR-028 unchanged, tests/core_standalone/factory_run_check.cpp

## Phase 5: User Story 3 - A song that starts over is used alone (P1)

**Goal**: a last reply that writes the whole answer again is the song.

**Independent Test**: an invented first part and a complete second text in core.factory_run.

- [X] T007 [US3] Take the restart alone, before repeated lines are looked for, but not when the earlier replies hold a `CHART` line and no `SONG` line, src/ai/factory/factory_join.cpp
- [X] T008 [US3] Tests: restart taken alone; held without `END OF SONG`; another first line is no restart; `CHART` above `SONG`; a cut between `CHART` and `SONG` joins; a whole song after comments only is used alone, tests/core_standalone/factory_run_check.cpp
- [X] T009 [US3] Record a restart in a run without `allow_continuation`: `restart.set_aside` holds "the numbers of the earlier replies, counted from 1", src/ai/factory/factory_run.cpp
- [X] T010 [US3] Test of T009 through the runner: `reply.txt` is the last reply, the record names the earlier one, tests/core_standalone/factory_run_check.cpp

## Phase 6: User Story 4 - Songs made before are looked at (P2)

**Goal**: a list by run and cell; no file changes.

**Independent Test**: the list in research.md R5.

- [X] T011 [P] [US4] Read the attempt records outside f200 for removed section lines, without writing, and state the counts, specs/4199-mg-4199-join-never-drops-a-section/research.md
- [X] T012 [P] [US4] State research's result for f200, specs/4199-mg-4199-join-never-drops-a-section/research.md

## Phase 7: Polish

- [X] T013 [P] Describe the hold and the restart in docs/cli/README.md
- [X] T014 [P] Amend MG-3912 FR-028, specs/3912-mg-3912-factory-reply-truncated/amendments/002.md
- [X] T015 Damage test on the final build: 0 undamaged cuts give another song; write the counts into tests/core_standalone/factory_seam_damage_check.cpp
- [X] T016 Run the product guards with `ctest --preset agent-ninja-product`, tests/gate_scope.cmake (met: the gate on 5a4c65af3e ran the preset windows-msvc-ninja-release, which holds every test of agent-ninja-product and more; 4,130 of 4,130 passed, judged by the independent reader 2026-12-23)

## Dependencies & Execution Order

- T002 before T003 before T004. T007 before T008. T009 before T010.
- User Stories 1 and 3 touch the same source file and are done one after the other. User Story 4 depends on nothing.
- T015 and T016 come last, on one build.

## Parallel Example

T011, T012, T013 and T014 touch different files.

## Implementation Strategy

User Story 1 stops the loss and can be used alone. User Story 3 must come with it, because otherwise a real restart would be held.

## Converge

Read on 2026-12-22 against commit 3576047170. Results: core.factory_run, core.factory_seam_damage, core.factory_songs and
core.factory_interleave passed on f006e925d4, whose product code is the same; cli.factory_cli_route passed on 3576047170 (475.71 s). With the
`SECTION` question taken out, core.factory_run failed with 5 lines about sections that come again. "run" is
tests/core_standalone/factory_run_check.cpp, "join" is src/ai/factory/factory_join.cpp, "route" is tests/cli/factory/test_factory_cli_route.cpp.

| Item | Met by | Gap |
|---|---|---|
| FR-001 | join 178 and 183; run 1131-1140 | none |
| FR-002 | join 184; run 1134; route, case `section_again` (the note holds the section's name) | none |
| FR-003 | join, one search for both ways of joining; run 1133-1135 | none |
| FR-004 | join 178-186; the MG-3912 cases, run 1086-1128, unchanged | none |
| FR-005 | join 228-242 and 403-413; src/ai/factory/factory_run.cpp 1082-1086; run 1456-1475 and 1580-1590 | none |
| FR-006 | join 230-234 and 406; run 1591-1594 | none |
| FR-007 | join 198-206 and 392-402; run 1096-1098 and 1613-1625 | none |
| FR-008 | route, case `section_again`: both replies stored, no second attempt | none |
| FR-009 | research.md R5 (1,821 attempt records read; f200 read by research) | a read record, not a test |
| FR-010 | docs/cli/README.md 945-947 and 962-964; specs/3912-mg-3912-factory-reply-truncated/amendments/002.md | none |
| FR-011 | invented charts in run; the planted fault of T004 | none |
| SC-001 | core.factory_seam_damage: the rows without damage and with a lost line break have 0 in the last column | none |
| SC-002 | the MG-3912 cases in core.factory_run | none |
| SC-003 | route, case `section_again`: no attempt 2 | none |
| SC-004 | research.md R5 | a read record, not a test |
| SC-005 | the texts named at FR-010 | none |
| US1 scenarios 1, 2, 4 | run 1131-1135 (with and without the line break and the setting) | none |
| US1 scenario 3 | run 1138 | none |
| US1 scenario 5 | route, case `section_again` | none |
| US2 scenario 1 | the MG-3912 cases in core.factory_run | none |
| US3 scenarios 1, 2 | run 1580-1594 and 1456-1475 | none |
| US3 scenarios 3, 4 | run 1096-1098 and 1613-1625 | none |
| US4 scenario 1 | research.md R5: no such song, so the list is empty | a read record, not a test |

Open: T016 (the product guards were not run on this branch yet).
