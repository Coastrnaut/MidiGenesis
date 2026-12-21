# Tasks: A composed song is named after its brief (MG-1399)

**Input**: spec.md, plan.md, contracts/compose.md. The acceptance text asks for a test.

## Phase 1: User Story 1 - the song has the name I gave it (P1)

- [X] T001 [US1] `briefTitle`: stated title, else first words: include/midigenesis/composer/brief.h, src/composer/brief.cpp (FR-002)
- [X] T002 [US1] `requestFromBrief` through the offline planner, with the composer's checks: src/composer/brief.cpp (FR-001)
- [X] T003 [US1] Option `--brief` and the title order in src/cli_ws/ws_cli.cpp (FR-001, FR-002, FR-005)

## Phase 2: User Story 2 - songs can be told apart (P1)

- [X] T004 [US2] Mark on shortened titles: src/composer/brief.cpp (FR-003)
- [X] T005 [US2] Preset name instead of the reference title: src/cli_ws/ws_cli.cpp, src/mcp/tools/song_workspace_tools.cpp (FR-004)

## Phase 3: Test and guide

- [X] T006 tests/cli/compose_title_from_brief.cmake (`cli.compose.title_from_brief`): six titles and the two long briefs (SC-001, SC-002)
- [X] T007 Describe `--brief` in docs/cli/README.md
- [x] T008 Run the test and the reference study's tests (run deferred to the final test run) (FR-005) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.

## Phase 4: Convergence

- [X] T009 Keep the tempo, key, metre and length of the brief when `--preset` is given as well; the preset wiped all four per FR-001 and contracts/compose.md (contradicts)
- [X] T010 Give a brief that names no metre the metre of its genre; a jig came out in 4/4 per FR-001 (partial)
- [X] T011 Keep a stated tempo above 200 or below 40 BPM and the stated length with it; the planner cut it without a word per FR-001 (partial)
- [X] T012 Cases for T009 to T011 in tests/core_standalone/tempo_beat_unit_check.cpp (written, not run)
- [X] T013 Correct docs/lab/reference/guides/workspace-cli.md, which still said that a song without `--title` keeps the reference title per FR-004 (contradicts)

## Phase 5: Convergence (amendment 001)

- [X] T014 Compose at the limit of 40 or 200 BPM and say so, instead of passing on a tempo that the composer refuses; replaces T011 per amendments/001.md (contradicts)
- [X] T015 Leave form, parts, tempo and key to the preset where the brief states none, so that the project stays the same per amendments/001.md (contradicts)
- [X] T016 Cases that compose the songs in tests/core_standalone/tempo_beat_unit_check.cpp (written, not run)
- [X] T017 Name the intended changes in docs/cli/README.md and docs/lab/reference/guides/workspace-cli.md
- [X] T018 `--tempo` names the real limits, 40..200 BPM; it said 20..400 and left the refusal to the composer, src/cli_ws/ws_cli.cpp; cases in tests/cli/compose_title_from_brief.cmake (written, not run)

## Phase 6: Convergence (a test for each half)

- [x] T019 cli.compose.title_from_brief: --title over a stated title, a record without text, an empty brief and one that asks to imitate an artist refused with no file changed, and the reference study without options, per FR-002, FR-004 and FR-005 (partial) (written, not run)
