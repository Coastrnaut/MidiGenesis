# Tasks: MG-3517

## Phase 1: The list (US1)

- [ ] T001 [US1] Write the case `ai.song_specialists_said` in `tests/mgl/plan_honesty_check.cpp` (FR-001, FR-002, SC-001 to SC-003)
- [ ] T002 [US1] Add `songSpecialists` and its text and JSON in `src/orchestration/specialists/specialist_stage.cpp`
- [ ] T003 [US1] Show it in `src/gui/ai_song_flow.cpp`; extend `tests/gui/test_ai_song_flow.cpp` (FR-003)
- [ ] T004 [US1] Add `specialists` in `src/cli/studio/studio_song.cpp` and refresh the command catalog page (FR-003)

## Phase 2: Role list and guide (US2)

- [ ] T005 [US2] Add the line in `src/orchestration/roles/role_catalog_view.cpp`; extend `tests/gui/test_role_catalog_panel.cpp` (FR-004)
- [ ] T006 [US2] Say it in both AI composer guides (FR-004)

## Phase 3: Finish

- [ ] T007 Register the case and its row in `tests/test-audit.tsv`; compile
- [ ] T008 Run the three tests (quickstart.md). Run deferred to the final test run.

T002 before T003 to T005. MVP: Phase 1.
