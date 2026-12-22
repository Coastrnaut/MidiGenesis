# Tasks: MG-2214 Library facts per location

**Input**: spec.md, plan.md, data-model.md, contracts/library-locations.md, research.md, quickstart.md

## Phase 1: Setup

- [ ] T001 Register `workspace_library_locations_check` (mg_core_tests) and CTest `backlog.cap_0573.ac01_library_facts_per_location` (PASS "workspace_library_locations_check: OK") in tests/workspace_import.cmake

## Phase 2: Foundational

- [ ] T002 Add `LocationFacts` (path, headSequence, versions, branches, lastCommit, interrupted, interruptedReason) and `LibraryEntry::locations` ("non-empty only when the identity was sighted at 2 or more paths", sorted by path) in include/midigenesis/workspace/library_index.h

## Phase 3: User Story 1 - each copy's facts kept and shown (P1)

**Independent test**: two sightings of one identity with different facts; the entry keeps both; save/load; list text and JSON show both.

- [ ] T003 [US1] Fill `locations` in `rebuildLibrary` for identities with 2+ distinct paths (newest sighting per path wins), clear on a single path in src/workspace/library_index.cpp
- [ ] T004 [US1] Write key `locations` only when non-empty in `libraryToJson`; read it in `libraryFromJson` (absent = empty; not an array, or an item without integer counts or string path = schema failure) in src/workspace/library_index.cpp
- [ ] T005 [US1] Clear `locations` with the ambiguity when `resolveWorkspace` finds or moves a location; keep it for missing entries in src/workspace/library_index.cpp
- [ ] T006 [US1] Print `  versions N, branches M` and `, interrupted: <reason>` after each `copy:` line for entries with records in src/cli_ws/ws_cli.cpp
- [ ] T007 [US1] Test: hand oracle for both locations, save/load roundtrip, same path twice, ambiguous to ok, missing keeps, resolve clears, damaged field refused, planted fault (newest-only) caught, in tests/core_standalone/workspace_library_locations_check.cpp

## Phase 4: User Story 2 - older files and single-location entries unchanged (P1)

- [ ] T008 [US2] Test: an independent older-format library text (ok, ambiguous and missing entries, no `locations`) loads and re-saves byte-identically; a single-location rebuild writes no `locations` key, in tests/core_standalone/workspace_library_locations_check.cpp

## Phase 5: Polish

- [ ] T010 [US1] CLI test slot `libraryListShowsLocations`: a saved library with per-location records lists each copy with its versions, branches and interrupted reason (text) and carries `locations` (--json); an entry without records prints as before, in tests/workspace_qt/test_ws_cli_library.cpp

- [ ] T009 Build mg_core_tests and midigenesis_ws; run `^(backlog\.cap_0573\..*|core\.workspace_library_standalone)$` and the ws CLI library tests; confirm no golden changed

## Dependencies

T001, T002 first; T003-T006 after T002; T007-T008 after T003-T006; T010 after T006; T009 last. US2 shares the files of US1.
