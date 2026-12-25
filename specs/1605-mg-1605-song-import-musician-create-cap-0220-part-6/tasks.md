# Tasks: MG-1605 sections of an imported song (coverage of CAP-0220 AC-7 and AC-8 by AC-3)

**CTest regex**: `^backlog\.cap_0220\.ac03_import_sections_and_chord_map$`
**Planted fault** (`planted-one-section`): in `estimateSections` (src/analysis/import_estimate.cpp:219), set `parts = {{0, 0}}` right after the same-music block (after line 224,
before the label loop; planting it earlier lets the 8-bar-block rule re-add sections), so the song gets a single section A1 over all bars. Expected: the test fails at song_open_check.cpp:470 (`sections.size() == 3`). Local and
uncommitted; reverted before any commit.

## Phase 1: Setup

- [x] T001 Merge main into the slot branch and build Release with the build token (`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target song_open_check mg_core_tests`)

## Phase 2: Foundational

- [x] T002 Confirm `backlog.cap_0220.ac03_import_sections_and_chord_map` is still registered in tests/workspace_import.cmake with `song_open_check estimate` and PASS_REGULAR_EXPRESSION `song_open_check: [a-z_]+ OK`; if it is gone or renamed, stop and report a gap (FR-003)

## Phase 3: User Story 1 - Sections from an import (P1)

**Independent test**: the regex passes on clean main.

- [x] T003 [US1] Run `ctest --preset agent-ninja-release -R "^backlog\.cap_0220\.ac03_import_sections_and_chord_map$" --timeout 900`; expect pass
- [x] T003a [US1] In the same run, confirm the no-estimate route (song_open_check.cpp:485-491) is part of the passing test, which holds FR-004 (stored songs and the import without the estimate unchanged)
- [x] T004 [US1] Re-read tests/core_standalone/song_open_check.cpp `estimate()` lines 463-503 and confirm each row of specs/1605-mg-1605-song-import-musician-create-cap-0220-part-6/data-model.md (rule: "every merged line has at least one check line; a line with none is a gap for a new id"); correct only the line numbers in data-model.md if the file moved

## Phase 4: User Story 2 - Coverage on record (P2)

**Independent test**: the planted fault swings the test pass -> fail -> pass.

- [x] T005 [US2] Apply `planted-one-section` in src/analysis/import_estimate.cpp, rebuild `song_open_check`, run the regex; expect fail at the 3-section check
- [x] T006 [US2] Revert with `git checkout -- src/analysis/import_estimate.cpp`, rebuild, rerun the regex; expect pass; `git status` shows no change under src/, tests/ or CMake files
- [x] T007 [US2] Write the swing result (fail line, pass after revert) into specs/1605-mg-1605-song-import-musician-create-cap-0220-part-6/quickstart.md under "Result"

## Phase 5: Polish

- [X] T008 Report to the lead: regex, coverage table, swing result, and that the product diff is empty (SC-003); the lead writes the ledger note (gate 4c review 2026-12-25: reported to the lead in the gate-4 tail records report of 2026-12-25: regex ^backlog\.cap_0220\.ac03_import_sections_and_chord_map$ passed in gate 4c test-product.log, coverage table in converge.md, swing result in quickstart.md Result, and no commit for MG-1605 touches src/, tests/ or CMake files (SC-003))

## Dependencies

T001 -> T002 -> T003 -> T004; T003 -> T005 -> T006 -> T007 -> T008. No parallel tasks (one build tree).

## Strategy

MVP is US1 (T001-T004). Estimate under 1 h; no split. Tests are offline; no provider call or spend.
