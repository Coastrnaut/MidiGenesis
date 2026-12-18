# Tasks: Tests for the user flows that are partly tested or not tested (first slice)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/user-flows-table.md, quickstart.md
**Tests**: this feature is tests; each story's deliverable is a test with a planted fault.

## Phase 1: Setup

- [x] T001 Merge local proto/1217 (MG-3532's tests/docs/failure_paths/) into feat/mg-3531-flow-tests and confirm docs.failure_paths is registered (tests/repo_check/CMakeLists.txt)

## Phase 2: Foundational

- [x] T002 Confirm the re-map of the six covered flows by reading each covering test body (tests/r6/end_user_paths/test_end_user_failure_paths.cpp, tests/gui/test_document_workspace.cpp, tests/gui/test_studio_shutdown.cpp, tests/gui/test_studio.cpp, the cli.r6_exit_codes_exact source) and record the slot names in research.md R1

## Phase 3: User Story 1 - one table says which flows are tested (P1)

Independent test: `ctest -R ^docs\.user_flows$` passes and prints 19 rows (covered 8, open 11) and 6 planted copies refused.

- [x] T003 [US1] Write tests/docs/user_flows/user-flows.tsv: header `id	flow	state	tests	note`; the 19 audit ids "each once"; state "covered or open"; tests "comma-separated CTest names ... or -"; note not empty
- [x] T004 [US1] Write tests/docs/user_flows/user_flows.cmake: include mode registers docs.user_flows (label docs); script mode reads the table and `ctest -N` names, applies the refusal rules of contracts/user-flows-table.md, then checks 6 planted copies in WORK
- [x] T005 [US1] Include the check from tests/repo_check/CMakeLists.txt beside failure_paths.cmake

## Phase 4: User Story 2 - an AI proposal never changes the song by itself (P1)

Independent test: core.propose_change_fuzz prints `propose_change_fuzz_check: OK (512 cases ...)`; core.propose_change_fuzz_planted prints `planted fault caught`.

- [x] T006 [US2] Write tests/core_standalone/propose_change_fuzz_check.cpp: seed 3531, 512 cases, class = index % 6 (kind, bad text, locked track, over limit, bad plan, valid control); song with a locked BASS track; music_theorist RoleToolSession propose tool; after each case the current sequence and content revision are unchanged, refused cases stage nothing, accepted cases are staged through CompositionState::stage and keep BASS identical (or the stage is refused) and are rejected afterwards; `planted` argument approves one staged change and must be caught
- [x] T007 [US2] Register core.propose_change_fuzz and core.propose_change_fuzz_planted in tests/core/CMakeLists.txt (links mg_mcp as core.role_tool_use does)

## Phase 5: User Story 3 - a refused locked edit leaves no phantom undo step (P2)

Independent test: `mg_studio_tests test_layered_roll_move lockedRefusalAddsNoUndoStep` passes; with MG_3531_PLANT=phantom it fails.

- [x] T008 [US3] Add slot lockedRefusalAddsNoUndoStep to tests/gui/test_layered_roll_move.cpp (classic song and song workspace; one real edit, one refused locked move, undo count unchanged, one Undo restores the pre-edit song; MG_3531_PLANT=phantom records an extra undo step after the refusal)

## Phase 6: User Story 4 - the studio program opens an existing workspace and lets go of it (P2)

Independent test: `ctest -R ^studio\.startup_workspace$` prints `studio_startup_workspace: OK`.

- [x] T009 [US4] Write tests/qt/studio_startup_workspace.cmake per contracts/user-flows-table.md (create, smoke window, released description, compose write, planted held copy refused)
- [x] T010 [US4] Register studio.startup_workspace in tests/qt/CMakeLists.txt beside studio.startup (same PATH and Qt environment; Qt builds only)

## Phase 7: User Story 5 - the guide explains two failure paths (P3)

Independent test: docs.failure_paths passes with S-18 and C-06 covered.

- [x] T011 [US5] Add sections "Piano roll draws without the graphics card" and "A studio script run was stopped" to docs/guides/troubleshooting.md (plain part and Reference part, as the file is laid out)
- [x] T012 [US5] Set rows S-18 and C-06 of tests/docs/failure_paths/failure-paths.tsv to name those sections and state covered

## Phase 8: Polish

- [x] T013 Build agent-ninja-release; run the quickstart tests, the touched areas' tests and `ctest --preset agent-ninja-product`; record the planted runs and results in quickstart.md Evidence
- [x] T014 Report W7-57 (File > New on an unsaved file song replaces it without asking; backlog MG-1672 AC-1) to the lead as a found gap, not fixed

## Follow-up tasks (not in this slice; open rows of the table)

- F1 W7-01: start screen through the real studio program (smoke run that reaches the start screen and a first song)
- F2 W7-43: View > Panels actions each open their panel in the window
- F3 W7-47: register planner action from the window
- F4 W7-54: FluidSynth preview fallback when no SoundFont or synth is present
- F5 W7-67: candidate decisions action from the window
- F6 W7-106: workspace MCP server over stdio end to end (initialize, open, propose, close)
- F7 W7-117: projectM render through the visual host
- F8 W7-118 and MG-3532 S-19: studio start with a missing DLL or Qt platform plugin (copied program folder with one file removed)
- F9 W7-57: once MG-1672 makes File > New ask on an unsaved file song, a window test with Cancel and Discard

## Dependencies

T001 → T002 → US1..US5 (independent of each other) → T013 → T014. US1's table names the tests of US2..US4, so T003's final counts are set after T006..T010 register.

## Parallel opportunities

T006/T007, T008, T009/T010 and T011/T012 touch disjoint files and can be written in any order.

## Implementation strategy

MVP is US1 plus US2 (AC-1 and AC-3); US3 and US4 add the two flow tests (AC-2); US5 closes the MG-3532 rows.
