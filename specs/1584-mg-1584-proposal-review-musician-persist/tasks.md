# Tasks: A selected bar range reaches the change request as the same musical range (MG-1584)

## Phase 1: Tests

- [x] T001 Write tests/core_standalone/context_range_check.cpp (song 4/4 bars 1-4, 3/4 from bar 5; selection of bars 4-6 across the change; a single-meter selection; a mid-bar selection; a preview text with the range line) and register `backlog.cap_0211.ac01_selected_range_carried_into_request` (pass on "context_range_check: OK") in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - the selected bars are the bars the request acts on (P1)

**Goal**: a selection across a meter change becomes the same bars in the request, confirmed by one range line.
**Independent test**: `backlog.cap_0211.ac01_selected_range_carried_into_request`.


- [x] T002 [US1] Add `EditorContext::widened` (bool, "default false", "not serialized": kept out of the request's canonical JSON and digest), `editorContextFromSelection`, `contextRangeTicks`, `contextRangeText` and `ContextActionPreview::rangeText` in include/midigenesis/orchestration/contextual_actions.h; implement in src/orchestration/contextual_actions.cpp (FR-001..FR-003)
- [x] T003 [US1] Set `rangeText` in `ContextActionService::preview` and print "Range: ..." under the first line of `ContextActionPreview::text()`, ending with "; the selection was widened to whole bars" when widened, in src/orchestration/contextual_actions.cpp; nothing else in the request or preview changes (FR-003, FR-004)
- [x] T004 [US1] Replace the GUI helper with `orch::editorContextFromSelection` in src/gui/context_ai_actions.cpp (FR-001)

## Phase 3: Polish

- [x] T005 Build `mg_core_tests` (and `mg_gui` for T004's compile) through the build token; run `^backlog\.cap_0211\.ac01_`; record here

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005. No [P] tasks: T002-T004 build on each other's declarations.

## Implementation strategy

One story (the MVP): tests first (T001), then the Qt-free core (T002, T003), then the GUI call site (T004).

## Results (2026-12-19)

Built targets `mg_core_tests` and `mg_gui` (agent-ninja-release, build token). Ran `ctest -R "^backlog\.cap_0[25][0-9][0-9]b?\."` through the test pool: 32 of 32 passed, including this feature's own tests. Under the coordinator's minimal-build rule (owner, 2026-12-18: own tests only) the wider suites named above are left to the batch gate.
