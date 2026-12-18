# Tasks: MG-3517

## Phase 1: The list (US1)

- [x] T001 [US1] Write the case `ai.song_specialists_said` in `tests/mgl/plan_honesty_check.cpp` (FR-001, FR-002, SC-001 to SC-003)
- [x] T002 [US1] Add `songSpecialists` and its text and JSON in `src/orchestration/specialists/specialist_stage.cpp`
- [x] T003 [US1] Show it in `src/gui/ai_song_flow.cpp`; extend `tests/gui/test_ai_song_flow.cpp` (FR-003)
- [x] T004 [US1] Add `specialists` in `src/cli/studio/studio_song.cpp` and refresh the command catalog page (FR-003)

## Phase 2: Role list and guide (US2)

- [x] T005 [US2] Add the line in `src/orchestration/roles/role_catalog_view.cpp`; extend `tests/gui/test_role_catalog_panel.cpp` (FR-004)
- [x] T006 [US2] Say it in both AI composer guides (FR-004)

## Phase 3: Finish

- [x] T007 Register the case and its row in `tests/test-audit.tsv`; compile
- [x] T008 Run the three tests (quickstart.md). Run deferred to the final test run.
  - Run 2026-12-18 on origin/proto/1217 25c2cb062 (Release, Ninja): ai.song_specialists_said, test_ai_song_flow and
    test_role_catalog_panel passed. The areas they touch passed too: 87 of 87 (song flow, studio song CLI, command
    catalog and CLI reference checks, role catalog, MCP) and 34 of 34 (ai.*, core.ai_*, mgl.*).

T002 before T003 to T005. MVP: Phase 1.

## Phase 4: Convergence (2026-12-12)

The code was compared with spec.md, plan.md and the contract. Found and done:

- [x] T009 `studio song create` and `song status` declare the new field in their output schema, so the command catalog page changed.
