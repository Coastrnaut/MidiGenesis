# Tasks: MG-1486 playability profile

**Input**: spec.md, plan.md, data-model.md, contracts/playability-profile.md
**Tests**: requested by the acceptance (`core.analysis.playability_profile`).

## Phase 1: Setup

- [ ] T001 Declare `PlayabilityKind`, `PlayabilityFinding`, `PlayabilityPart`, `PlayabilityReport`, `HandSpan`, `handSpanFor`, `playabilityProfile` and `playabilityText` per data-model.md in include/midigenesis/analysis/playability_profile.h

## Phase 2: Foundational

- [ ] T002 Implement the hand-span table (acoustic_piano 2 hands / 14 semitones, electric_piano 2 / 14) and `handSpanFor` in src/analysis/playability_profile.cpp
- [ ] T003 Implement part selection (role not drums or percussion, channel not 9) and instrument resolution with source ("program" | "role default" | "tuning") via `theory::instrumentForTrack` in src/analysis/playability_profile.cpp

## Phase 3: User Story 1 - polyphony by bar and note (P1)

**Independent test**: flute two-note chord and violin three notes are listed with bar, beat, name and limit.

- [ ] T004 [US1] Implement the polyphony sweep (sounding = start <= t < end, length > 0) and located findings (tick, 1-based bar and beat, pitch name, measured, limit, instrument) in src/analysis/playability_profile.cpp
- [ ] T005 [US1] Write the planted-song test for polyphony findings and the within-limit part in tests/analysis/playability_profile_check.cpp

## Phase 4: User Story 2 - keyboard hand span (P1)

**Independent test**: piano C2/C4/C6 reports 3 hands; C3 E3 G3 C5 E5 reports nothing; a non-keyboard part says "not checked".

- [ ] T006 [US2] Implement greedy hand grouping over sounding pitches (held notes included) and hand-span findings in src/analysis/playability_profile.cpp
- [ ] T007 [US2] Add hand-span cases (three groups, two hands, non-keyboard not checked) to tests/analysis/playability_profile_check.cpp

## Phase 5: User Story 3 - nothing else changes (P2)

- [ ] T008 [US3] Implement `playabilityText` (finding, part and totals lines of the contract) and the deterministic order (tick, part order, pitch) in src/analysis/playability_profile.cpp
- [ ] T009 [US3] Add text, determinism, song-unchanged, drums-skipped, touching-notes and empty-song cases to tests/analysis/playability_profile_check.cpp

## Phase 6: Polish

- [ ] T010 Register `core.analysis.playability_profile` (mg_core_tests, PASS_REGULAR_EXPRESSION "playability_profile_check: OK") in tests/analysis/CMakeLists.txt
- [ ] T011 Build mg_core_tests through the build token and run `ctest -R "^core\.analysis\.playability_profile$"`

## Dependencies

T001 -> T002, T003 -> T004 -> T006 -> T008; tests follow their implementation; T010 before T011. US1 and US2 share one file, so no parallel tasks.

## Implementation strategy

MVP is US1 (polyphony); US2 and US3 complete the acceptance in the same file.
