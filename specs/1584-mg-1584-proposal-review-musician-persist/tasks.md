# Tasks: A selected bar range reaches the change request as the same musical range (MG-1584)

## Phase 1: Tests

- [ ] T001 Write tests/core_standalone/context_range_check.cpp (song 4/4 bars 1-4, 3/4 from bar 5; selection of bars 4-6 across the change; a single-meter selection; a mid-bar selection; a preview text with the range line) and register `backlog.cap_0211.ac01_selected_range_carried_into_request` (pass on "context_range_check: OK") in tests/core/CMakeLists.txt

## Phase 2: User Story 1 (P1)

- [ ] T002 [US1] Add `EditorContext::widened`, `editorContextFromSelection`, `contextRangeTicks`, `contextRangeText` and `ContextActionPreview::rangeText` in include/midigenesis/orchestration/contextual_actions.h; implement in src/orchestration/contextual_actions.cpp (FR-001..FR-003)
- [ ] T003 [US1] Set `rangeText` in `ContextActionService::preview` and print "Range: ..." under the first line of `ContextActionPreview::text()` in src/orchestration/contextual_actions.cpp (FR-003)
- [ ] T004 [US1] Replace the GUI helper with `orch::editorContextFromSelection` in src/gui/context_ai_actions.cpp (FR-001)

## Phase 3: Polish

- [ ] T005 Build `mg_core_tests` (and `mg_gui` for T004's compile) through the build token; run `^backlog\.cap_0211\.ac01_`; record here

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005.
