# Tasks: MG-387 History search

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/history-search.md](contracts/history-search.md)
**Tests**: required (test-first; red-phase log in .autonomy/evidence/MG-387/red.log)

## Phase 1: Setup

- [X] T001 Merge main until MG-382..MG-386 (version diff, restore) are present; confirm `include/midigenesis/workspace/version_diff.h` exists

## Phase 2: Foundational (tests first)

- [X] T002 Write the header contract in include/midigenesis/workspace/history_search.h (HistoryEntry, HistoryQuery "limit 1..1000 (default 200)", HistoryPage, HistoryIndex, historyFacts, scanHistory)
- [X] T003 Write tests/core_standalone/workspace_history_search_check.cpp with the planted fixture (Piano/Bass, intro bars 0-7, chorus 8-15, agents bass/harmony, profiles local-qwen/claude, injected clock) and register `core.workspace_history_search_standalone` in tests/workspace_alternatives.cmake
- [X] T004 Add a stub src/workspace/history_search.cpp to mg_core (src/CMakeLists.txt) returning empty results; build and record the failing run in .autonomy/evidence/MG-387/red.log

## Phase 3: User Story 1 - agent and provider (P1)

- [X] T005 [US1] Implement historyFacts attribution (author kind, role, author, operation, provider, time, recorded) in src/workspace/history_search.cpp
- [X] T006 [US1] Implement lookup lists for author kind, role, profile, model (trimmed, ASCII lower case) and query intersection in src/workspace/history_search.cpp
- [X] T007 [US1] Planted checks: role bass only, any agent excludes person/system, profile and model filters, derived metadata never matches a provider

## Phase 4: User Story 2 - time, instrument, section (P1)

- [X] T008 [US2] Compute touched tracks (id, name, program) and touched sections (label, start bar; note start, chord start or section change within [startBar, startBar+bars) bars of either side) from diffEnvelopes against the first parent (empty song for the initial version)
- [X] T009 [US2] Time window (inclusive, from <= to else ws.search.query) over a (time, sequence) array; instrument forms `trk:<n>`, `program:<0..127>`, name; section forms `bar:<n>`, label
- [X] T010 [US2] Planted checks: Strings-only version, chorus section, window edges inclusive, reversed window refused, malformed program refused

## Phase 5: User Story 3 - decision (P2)

- [X] T011 [US3] Index decisions by result revision; reject decisions by base revision
- [X] T012 [US3] Planted checks: approve, merge, restore results; reject on V lists V

## Phase 6: User Story 4 - indexed, stable, restart (P1)

- [X] T013 [US4] Ordering by sequence descending, limit and cursor (`before`), next cursor; branch filter (ws.service.branch for unknown); examined count
- [X] T014 [US4] HistoryIndex::extend indexes only versions above lastSequence
- [X] T015 [US4] Seeded: 200 histories x 20 random queries equal scanHistory in content and order; paging concatenation equals the unpaged result; examined <= shortest list; extend == rebuild; store inventory identical before/after (nothing written); 500-version timing printed
- [X] T016 [US4] Reopen on a real SQLite workspace gives the same ordered results: covered by tests/gui/test_studio_history_search.cpp filtersAndReopen (one real-file test instead of a second slot in test_workspace_versions)

## Phase 7: Studio

- [X] T017 src/gui/history_search_dialog.{h,cpp}: filters, Search (default), results list (accessible name "History search results"), Esc closes; read only
- [X] T018 Edit > Search history... (Ctrl+Alt+H) in src/gui/mainwindow.cpp; StudioDocument::searchHistory in src/gui/document.{h,cpp}
- [X] T019 tests/gui/test_studio_history_search.cpp (filters, keyboard, accessible names, nothing written) RUN_SERIAL if it starts the studio

## Phase 8: Polish

- [X] T020 [P] Source S800 in docs/research/sources.json and source-register.md; note docs/round3/research/mg-387-history-search.md; research-review inventory row; `python -I scripts/research_check.py`
- [X] T021 [P] Keyboard reference, capability map and UX inventory regenerated for the new command and dialog
- [X] T022 Release build, targeted ctest, Qt-free core build and core ctest; logs under .autonomy/evidence/MG-387/

## Dependencies

T001 -> T002..T004 -> US1/US2/US3 (T005..T012, same file, sequential) -> US4 -> Studio -> Polish. T020/T021 parallel.

## Optional real validation

Owner walkthrough of the search window on a real song history (not required; not claimed).

## Phase 9: Convergence

- [X] T023 Exercise search on a read-only workspace (index built and queried after the store is set read-only) in tests/core_standalone/workspace_history_search_check.cpp per FR-010 (partial)
