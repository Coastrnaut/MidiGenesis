# Tasks: Originality screen over all voices, with both matched spans (MG-3806)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/combined-screen.md

## Phase 1: Setup

- [X] T001 Create include/midigenesis/analysis/originality_spans.h with the constants of data-model.md ("`notes` 8, `beats` 8, `pitches` 3"; "`changed_in_a_row` 2, `changed_share` 0.25, `seed_notes` 4"; at most 64 entries) and add the mode `Combined` and the option `baseline` to include/midigenesis/analysis/originality_screen.h

## Phase 2: Foundational

- [X] T002 In src/analysis/originality_spans.cpp build the lines of a song: voice lines of all pitched tracks merged, the merged top line of every pair of the first 16 pitched tracks, each track's top line; every note keeps its track

## Phase 3: User Story 1 - a copy spread over two tracks (P1)

**Independent test**: `backlog.r8_360.ac09_all_voices_combined_fingerprint`

- [X] T003 [US1] Write case `combined` in tests/core_standalone/screen_modes_check.cpp: a line split over two tracks with a bass on other beats is clear in `top`, has no place and no equal intervals in `all_voice` (its contour share alone also hits an unrelated reference) and is a hit in `combined` that names both tracks; an unrelated reference is clear in `combined`; the `top` and `all_voice` reports have no new field
- [X] T004 [US1] Write the seeded locator in src/analysis/originality_spans.cpp: constant transposition, seeds of 4 equal notes, growth over changed notes within the tolerance
- [X] T005 [US1] Add the combined block and the outcome rule ("`hit` only when `spans.entries` is not empty") to src/analysis/originality_screen.cpp
- [X] T006 [US1] Accept `--mode combined` in src/cli/studio/studio_screen.cpp and describe the new fields in its output schema

## Phase 4: User Story 2 - both places, and no short hit (P1)

**Independent tests**: `backlog.r8_360.ac04_locator_and_short_span`, `backlog.r8_360.ac07_both_spans_and_within_song_reuse`

- [X] T007 [US2] Write case `spans` in tests/core_standalone/screen_modes_check.cpp: copies with changed notes, transposed and moved to other bars, are located at the exact bars of both songs; excerpts of 7 notes, of 7 beats and of 2 pitches are no hits, also when they are the whole reference; the exact minimum is a hit
- [X] T008 [US2] Apply the minimum, count `short_matches`, list `longest_short`, set `below_minimum_span` and take one span per place in src/analysis/originality_spans.cpp and src/analysis/originality_screen.cpp

## Phase 5: User Story 3 - reuse within the song (P2)

**Independent test**: `backlog.r8_360.ac07_both_spans_and_within_song_reuse`

- [X] T009 [US3] Write case `both_spans` in tests/core_standalone/screen_modes_check.cpp: a hit gives the bars of both occurrences; a repeat in the song is listed in `within_song_reuse` with both bar ranges and the outcome against an unrelated reference is clear
- [X] T010 [US3] Write the search for reuse at two places that do not overlap in src/analysis/originality_spans.cpp

## Phase 6: User Story 4 - the baseline (P2)

**Independent test**: `backlog.r8_360.ac02`

- [X] T011 [US4] Write case `baseline` in tests/core_standalone/screen_modes_check.cpp: the exported `originality_screen.json` has a value for every reference, higher for a transposed copy than for an unrelated one; without the baseline the file equals the report of the mode `top`; without references the status is `absent`
- [X] T012 [US4] Write the piano-roll cosine in src/analysis/originality_spans.cpp and turn it on in src/export/package.cpp

## Phase 7: Polish

- [X] T013 Register the four tests in tests/screen_modes_core.cmake and add their rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T014 Build mg_core_tests and midigenesis_studio_core; run the four tests and the regression list of quickstart.md; measure one 5000-note song against a reference of the same size (under 5 s, plan.md)
- [X] T015 Take each rule out once, see its test fail and record it in specs/3806-mg-3806-originality-screen-all-voices-and-spans/quickstart.md

## Dependencies

T001 -> T002 -> T004 -> T005; T008 after T005; T010 after T004; T012 after T001; T013 to T015 last. Tests are written
before the code of their story. Stories 3 and 4 do not depend on each other.

## Implementation strategy

Story 1 alone already finds the split copy. Stories 2 to 4 make the hit checkable. All land in one commit series.
