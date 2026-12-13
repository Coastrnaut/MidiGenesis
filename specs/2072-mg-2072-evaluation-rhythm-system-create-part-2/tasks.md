# Tasks: MG-2072 AC-4

## Phase 1: The function (US2)

- [ ] T001 [US2] Write `engines.drum_feel` with the planted version of one shift for all drums (FR-001 to FR-005, SC-001, SC-002)
- [ ] T002 [US2] Write `applyDrumFeel` in `src/generators/textures/drum_feel.cpp` (FR-001 to FR-005)

## Phase 2: A song with feel (US1)

- [ ] T003 [US1] Add the compile option, the stored percentage and the replay (FR-006, FR-008)
- [ ] T004 [US1] Add `--drum-feel` and its help text; write `cli.mgl_drum_feel_flag` (FR-006, FR-007, FR-009, SC-003)

## Phase 3: The AI tool (US3)

- [ ] T005 [US3] Add `feel_percent` to `rhythm.drums`; extend `test_mcp_rhythm`; refresh the tool catalog page (FR-007, FR-009)

## Phase 4: Finish

- [ ] T006 Register the tests and their rows in `tests/test-audit.tsv`; compile
- [ ] T007 Run the three tests (quickstart.md). Run deferred to the final test run.

T002 before T003 and T005. MVP: Phases 1 and 2.
