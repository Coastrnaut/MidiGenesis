# Tasks: MG-467 Role catalog view

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-catalog.md
**Tests**: required (constitution V, test-first); red log in `.autonomy/evidence/MG-467/red-phase.log` before implementation.

## Phase 1: Setup

- [X] T001 Create `tests/agentviz.cmake` (Qt-free checks of the agent visualization phase) and include it from `tests/CMakeLists.txt`
- [X] T002 [P] Research notes and sources S840, S841 in `docs/round3/research/mg-467-role-catalog-view.md`, `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md`

## Phase 2: Foundational

- [X] T003 Header stubs `include/midigenesis/orchestration/agent_viz.h` (VizCue table, `vizStatusColor`, `containsPercentOrEstimate`) and `include/midigenesis/orchestration/role_catalog_view.h` per contracts/role-catalog.md, with stub `.cpp` files in `src/orchestration/` returning empty results (so tests compile and fail)

## Phase 3: User Story 1 - roles and real capabilities (P1)

Independent test: no session -> 20 roles in contract order; capability oracle from the role, task-kind, coordinator and tool tables; contract-only roles labelled.

- [X] T004 [US1] Core check `tests/core_standalone/agentviz_role_catalog_check.cpp`: 20 ids in `builtinRoleProfiles()` order; per role `proposesChanges`, `mayUseProvider`, task kinds (oracle: loop over `allTaskKinds()`), coordinator stage, tool count (`roleToolNames`), runnable; no-session statuses Available/ContractOnly; register `core.agentviz_role_catalog` in `tests/agentviz.cmake` (FR-001..003)
- [X] T005 [US1] Implement `roleCapability`, cue table and `buildRoleCatalog(nullptr, ...)` in `src/orchestration/agent_viz.cpp`, `src/orchestration/role_catalog_view.cpp`

## Phase 4: User Story 2 - four statuses (P1)

Independent test: a stored session on the memory store whose tasks give the four statuses; words, unique symbols, exact counts; zero writes.

- [X] T006 [US2] Extend the core check: SessionService session (planSongDag, one section) with moves to running (harmony), succeeded (form), cancelled (bass@s01) -> assigned/completed/skipped/available/contract only; mixed succeeded+cancelled -> completed; failed/interrupted/uncertain -> assigned; unknown role counted apart; symbols unique per status; no `%` in `text()`; store snapshot (sessions, tasks, events, branch heads, max sequence) unchanged after `roleCatalogFor` (FR-004..006, FR-008, SC-002, SC-003)
- [X] T007 [US2] Implement `roleWorkFromSession`, status rules and counts, `RoleCatalog::text()` in `src/orchestration/role_catalog_view.cpp`

## Phase 5: User Story 3 - source choice (P2)

- [X] T008 [US3] Extend the core check: two sessions -> `roleCatalogSources` lists None, newest session first, older second; composer record in the latest checkpoint draft listed; MG-330 word mapping (approved/done -> succeeded, skipped, unknown word -> assigned with "unknown status"); corrupt/missing session -> every status Unknown with the error named (FR-007, FR-012)
- [X] T009 [US3] Implement `roleWorkFromComposerSession`, `roleCatalogSources`, `roleCatalogFor` (read snapshot only) in `src/orchestration/role_catalog_view.cpp`

## Phase 6: Panel

- [X] T010 GUI test `tests/gui/test_role_catalog_panel.cpp`: legacy note; attached SQLite workspace with a stored session -> statuses and counts per role, source switch, Refresh, keyboard (Down moves the current role and the detail follows), `namingDefects` empty, no `%`, history/branches unchanged (FR-009..011, SC-004)
- [X] T011 Implement `src/gui/role_catalog_panel.{h,cpp}` (source combo, role list with symbol + word + token colour, detail, Refresh, status; re-read on `StudioDocument::changed`; no timer)

## Phase 7: Polish and verification

- [X] T012 Release build, targeted ctest (`agentviz|role_catalog`), core-only Release build and test; logs in `.autonomy/evidence/MG-467/`
- [X] T013 [P] `python -I scripts/research_check.py`; `ctest --preset windows-msvc-release -R "^(governance|docs)\."`

Optional real validation: none (no provider or device involved; owner may view the panel in the studio once docked).

## Dependencies

T001, T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012. T002 and T013 independent.
MVP: US1 + US2.

## Phase 8: Convergence

- [X] T014 Resolve the panel theme from the palette's window colour against the light, dark and high-contrast token `window` colours (exact match first, then lightness) in `src/gui/agent_viz_style.cpp`, so a high-contrast studio palette selects the high-contrast status tokens; cover it in `tests/gui/test_role_catalog_panel.cpp` per FR-010 (partial)
