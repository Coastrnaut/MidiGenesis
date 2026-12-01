# Tasks: MG-469 Progress map

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/progress-map.md
**Tests**: required (test-first); red log in `.autonomy/evidence/MG-469/red-phase.log` before implementation.

## Phase 1: Setup

- [X] T001 [P] Research notes and source S843 (reused S622, S691) in `docs/round3/research/mg-469-progress-map.md`, `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md`
- [X] T002 Register `core.agentviz_progress_map` in `tests/agentviz.cmake`

## Phase 2: Foundational

- [X] T003 Header `include/midigenesis/orchestration/progress_map.h` per contracts/progress-map.md with a stub `src/orchestration/progress_map.cpp` (empty map) so the tests compile and fail

## Phase 3: User Story 1 - statuses per cell (P1)

Independent test: an independent oracle over stored rows and moves equals every cell; no percent.

- [X] T004 [US1] Core check `tests/core_standalone/agentviz_progress_map_check.cpp`: two sections x Bass/Drums plus a "Strings" missing-track row; form approved by the person, harmony completed by the system (draft), motif waiting (draft), bass@s01 running, rhythm@s01 failed (blocks orchestration@s01 and expression@s01), rhythm@s02 and review cancelled (orchestration@s02 and expression@s02 blocked by a cancelled prerequisite), bass@s02 on Strings queued; spot checks per cell; oracle using the stored graph's `dependsOn`; every status word has a cue; zero writes; missing session refused (FR-001..FR-005, FR-008, SC-001..SC-003)
- [X] T005 [US1] Implement `taskProgress`, `buildProgressMap`, `ProgressCell::text`, `ProgressMap::cellLabel/text/cellsWithStatus`, `progressMapFor` in `src/orchestration/progress_map.cpp`; add cues "not started", "draft", "approved", "blocked" to `src/orchestration/agent_viz.cpp`

## Phase 4: User Story 2 - inspect a cell (P1)

- [X] T006 [US2] GUI test `tests/gui/test_progress_map_panel.cpp`: legacy grid all not started with the reason; SQLite workspace with a running whole-song task -> every cell "running (1 running" with the symbol and token colour; `selectCell` returns the stored task id; arrow keys move between cells; naming defects empty; no writes (FR-006, FR-009, FR-010, SC-004)
- [X] T007 [US2] Implement `src/gui/progress_map_panel.{h,cpp}` (session combo newest first, grid with headers incl. "(not in the song)" and "Outside sections", detail list, Refresh, status counts)

## Phase 5: User Story 3 - choose the session (P2)

- [X] T008 [US3] Keep the chosen session across refreshes and default to the newest in `src/gui/progress_map_panel.cpp` (FR-007)

## Phase 6: Polish and verification

- [X] T009 Release build, targeted ctest (`agentviz|progress_map`), core-only Release build and test; logs in `.autonomy/evidence/MG-469/`
- [X] T010 [P] `python -I scripts/research_check.py`; `ctest --preset windows-msvc-release -R "^(governance|docs)\."`

Optional real validation: none.

## Dependencies

T002, T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009. T001 and T010 independent. MVP: US1 + US2.
