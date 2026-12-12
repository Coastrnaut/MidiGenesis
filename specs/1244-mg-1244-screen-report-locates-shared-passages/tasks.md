# Tasks: Screen report locates shared passages (MG-1244)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/passage.md, quickstart.md

## Phase 1: Setup

- [X] T001 Keep the song line index in the MG-1243 run record (`songLine`) in src/analysis/originality_screen.cpp

## Phase 2: Foundational

- [X] T002 Add a span writer: track, start_tick (first onset), end_tick (end of last note), bars [bar of start + 1, bar of (end - 1) + 1] from a song's TimeMap; a reference without a whole song uses a 480-per-quarter 4/4 TimeMap, in src/analysis/originality_screen.cpp

## Phase 3: User Story 1 - a quote is located in both songs (P1)

**Independent test**: `core.screen_passage`.

- [X] T003 [US1] Write `passage` {located true, song, reference} on every match with a run of at least two notes, else {located false, reason "no exact shared run"}, in src/analysis/originality_screen.cpp
- [X] T004 [US1] Add case `passage` to tests/core_standalone/screen_modes_check.cpp (reference bars 9-10 at song bars 17-18: song bars [17, 18], reference bars [9, 10]; rerun byte-identical, SC-003) and register it in tests/screen_modes_core.cmake

## Phase 4: User Story 2 - each source gets its own span (P1)

- [X] T005 [US2] Extend case `passage` in tests/core_standalone/screen_modes_check.cpp: two sources (the second the pitch mirror of the first) with equal overlaps, song quoting A bars 9-10 at bars 5-6 and B bars 25-26 at bars 17-18; each match its own spans; labels swapped, spans follow the notes; a near-literal-only match is not located

## Phase 5: User Story 3 - on the command line (P2)

- [X] T006 [US3] Describe `matches[].passage` in the output schema in src/cli/studio/studio_screen.cpp
- [X] T007 [US3] Add case `passage` to tests/cli/studio/screen/screen_modes.cmake (quote_song.mgl against refs_long.json: song bars [3, 4], reference bars [9, 10], identical reruns) and the foreach list in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T008 Regenerate tests/fixtures/r6_screen/golden_screen.json (only added fields may differ, FR-004) and run the MG-669 screen tests and quickstart.md steps

## Dependencies

T001 -> T002 -> T003 -> T004/T005; T006 after T003; T007 after T006; T008 last.

## Implementation strategy

MVP is US1 (T001-T004); US2 adds the swapped-label control; US3 the CLI.

## Phase 7: Convergence

- [X] T009 Add a deterministic not-located match (same pitches, quarters against dotted halves) to the passage case in tests/core_standalone/screen_modes_check.cpp, since the tripled-length check may meet a chance short run, per FR-003 (partial)
