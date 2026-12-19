# Tasks: MG-1487 phrase-anchored interlock

**Input**: spec.md, plan.md, data-model.md, contracts/phrase-interlock.md
**Tests**: requested by the acceptance (`core.metric.interlock_selected_phrase`).

## Phase 1: Setup

- [ ] T001 Declare `PartFill`, `PhraseInterlock`, `phraseInterlock` (returns `Result<PhraseInterlock>`) and `phraseInterlockText` per data-model.md in include/midigenesis/analysis/phrase_interlock.h

## Phase 2: Foundational

- [ ] T002 Implement the selection check and clipping (refuse `interlock.bad_phrase` when firstBar < 1, bars < 1, no positive-length note, or firstBar after the song's last bar = bar of the last note's end - 1) in src/analysis/phrase_interlock.cpp
- [ ] T003 Build the grid with `detail::makeSixteenthGrid(song, rhythmSettingsFrom(song))` and the per-part occupied slot sets (parts = tracks with positive-length notes, in track order) in src/analysis/phrase_interlock.cpp

## Phase 3: User Story 1 - phrase reading (P1)

**Independent test**: bars 5-8 name the guitar while the song's busiest part is the drums; bars 1..last onset bar equal `groove.complementary_coverage`.

- [ ] T004 [US1] Implement the phrase slot count, busiest part (earliest track on ties), union, share, per-part fills and the whole-song busiest part in src/analysis/phrase_interlock.cpp
- [ ] T005 [US1] Write the planted-song test (phrase busiest differs from the song's, per-part fills, whole-range equality with `groove.complementary_coverage` from `computeExtendedMetrics`) in tests/analysis/phrase_interlock_check.cpp

## Phase 4: User Story 2 - unknowns and refusals (P2)

- [ ] T006 [US2] Implement the unknown reasons "fewer than two parts with notes in the phrase" and "the busiest part occupies every grid slot of the phrase" in src/analysis/phrase_interlock.cpp
- [ ] T007 [US2] Add unknown, refusal and clipping cases to tests/analysis/phrase_interlock_check.cpp

## Phase 5: Polish

- [ ] T008 Implement `phraseInterlockText` (summary line, one line per other part) in src/analysis/phrase_interlock.cpp and check its lines in tests/analysis/phrase_interlock_check.cpp
- [ ] T009 Register `core.metric.interlock_selected_phrase` (mg_core_tests, PASS_REGULAR_EXPRESSION "phrase_interlock_check: OK") in tests/analysis/CMakeLists.txt
- [ ] T010 Build mg_core_tests through the build token and run `ctest -R "^core\.metric\.interlock_selected_phrase$"`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T008; tests follow their implementation; T009 before T010. One source file, so no parallel tasks.

## Implementation strategy

MVP is US1; US2 adds the unknowns and refusals in the same file.
