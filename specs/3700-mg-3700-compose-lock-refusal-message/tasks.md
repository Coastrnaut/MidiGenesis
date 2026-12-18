# Tasks: Compose refusal on a locked song names the lock (MG-3700)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/compose-locked.md, quickstart.md
**Tests**: requested by the acceptance criteria (AC-1..AC-3).

## Phase 1: Setup

- [ ] T001 Reproduce the old refusal on the workbench fixture with the Release `midigenesis_ws` (import tests/fixtures/mgl/workbench/plan.mgl, compose -> exit 7 `ws.service.not_permitted`) and note it in research.md R1 (done during specify; confirm on the branch build)

## Phase 2: Foundational

- [ ] T002 Add the helper `describeComposeLock(head, reference, key)` in src/orchestration/full_song_workflow.cpp (anonymous namespace) that turns a lock key into the ITEM words of data-model.md: `chord:I` -> "the locked chord SYMBOL of bar B (the new song puts NEW there)" or "(the new song has no chord there)"; `track:NAME[#n]` -> "the locked track NAME"; `note:ID` -> "a locked note of track T in bar B"; `section:L` -> "the locked section L (bars A-B)"; `region:ID` -> "the region lock ID"; any other key verbatim; bars 1-based

## Phase 3: User Story 1 - the refusal names the lock (P1)

**Goal**: compose on a song with any lock refuses with `ws.service.locked`, names the first changed lock, the count of the rest, "nothing was written" and the way on; writes nothing.
**Independent test**: tests/cli/compose_locked.cmake on the workbench fixture.

- [ ] T003 [US1] In `runFullSongWorkflow` (src/orchestration/full_song_workflow.cpp), after the main head is read and the reference is composed and before the first `ws::saveCandidate`, check `lockSummaryOf(head score)`; when it has any entry, take `lockViolations(head, reference)` (first item, count of the rest) or else the first summary entry with " (compose would remove its lock)", and return the `ws.service.locked` error with the contract message
- [ ] T004 [US1] Write tests/cli/compose_locked.cmake: import the fixture, record `history --json` (all branches), compose -> exit 7; the text and `--json` refusal carry `ws.service.locked`, "bar 2", "Am", "the new song" and "nothing was written"; history listing identical afterwards
- [ ] T005 [US1] Register `cli.compose_locked` in tests/cli/CMakeLists.txt (judged by exit code, offscreen env as the neighbouring compose drivers)

## Phase 4: User Story 2 - lock-free songs unchanged (P1)

- [ ] T006 [US2] In tests/cli/compose_locked.cmake also import a lock-free copy of the fixture (the LOCK clause removed into WORK) and compose it: exit 0
- [ ] T007 [US2] Run the existing compose and full-song tests (core.full_song_standalone, core.compose_route, cli.r6_compose_empty_folder, cli compose_title_from_brief, end_user_cli, journeys) unchanged: no pinned hash changes

## Phase 5: User Story 3 - planted old message fails (P2)

- [ ] T008 [US3] In tests/cli/compose_locked.cmake run the same message check (a function) on the planted text "error: ws.service.not_permitted: only the person can lock or unlock material" and require it to fail

## Phase 6: Polish

- [ ] T009 Update docs/cli/README.md (compose: a song with locked material is refused with ws.service.locked, naming the lock) if compose refusals are documented there
- [ ] T010 Build Release through the token, run the targeted tests (quickstart.md), tick tasks, commit

## Dependencies

T002 -> T003 -> T004/T005/T006/T008 -> T007 -> T010. T009 is independent.

## Parallel opportunities

T009 can run beside T004-T008 (different files).

## Implementation strategy

MVP = US1 (T002-T005); US2 and US3 extend the same driver; one build and one targeted test run.
