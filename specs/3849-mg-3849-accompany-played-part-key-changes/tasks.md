# Tasks: Accompaniment of a played part follows key changes (MG-3849)

**Input**: Design documents from `specs/3849-mg-3849-accompany-played-part-key-changes/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/accompany-keys.md

**Tests**: requested by the acceptance (AC-1: key per stretch, byte-identity, planted single-key reading).

## Phase 1: Setup

- [ ] T001 Register the new check program `accompany_key_change_check` and CTest `core.harmony.accompany_key_change` (PASS_REGULAR_EXPRESSION "accompany_key_change_check: OK", TIMEOUT 300) in tests/generators/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add `std::vector<KeyStretch> keys;` ("the key stretches used, in bar order") to `AccompanyReport` and update the MG-1535 comment to say the chords are chosen per key stretch, in include/midigenesis/generators/harmonize.h

## Phase 3: User Story 1 - Accompaniment in the right key after a key change (P1)

**Goal**: chords per key stretch; report lists the stretches.
**Independent test**: two-key fixture (C major bars 1-4, Eb major bars 5-8).

- [ ] T003 [US1] Replace the single-key choice in `accompanyPlayedPart` with `keyStretches(played, firstBar, lastBar)` and `harmonizeStretches(...)`; fill `report->keys` and the summed counts, in src/generators/harmonize.cpp
- [ ] T004 [US1] Write the two-key step: every chord in bars 1-4 has only C major scale tones and every chord in bars 5-8 only Eb major ones; a chord starts at bar 5; no chord crosses it; bass roots follow the chords; report lists 2 stretches (C major 0-3, Eb major 4-7), in tests/core_standalone/accompany_key_change_check.cpp
- [ ] T005 [US1] Write the planted step: a single-key accompaniment over the two-key fixture (old reading, harmonizeMelody in C major for bars 1-8) fails the same key-conformance check, in tests/core_standalone/accompany_key_change_check.cpp
- [ ] T006 [US1] Write the late-start step (part from bar 3, change at bar 5: 2 stretches, bars 3-4 and 5-8) and the key-map-kept step (key, key changes, keyDeclared copied), in tests/core_standalone/accompany_key_change_check.cpp

## Phase 4: User Story 2 - Single-key songs are unchanged (P1)

**Goal**: byte-identical single-key output.
**Independent test**: recompute the old path in the test and compare whole result JSON.

- [ ] T007 [US2] Write the byte-identity step: for a single-key song, a song whose change lies at or before the first played bar, and a song whose change lies after the last played bar, rebuild the old result (harmonizeMelody in the key at the first played bar, then CHORDS/BASS as before) and compare `toJson` dumps; report lists 1 stretch, in tests/core_standalone/accompany_key_change_check.cpp

## Phase 5: Polish

- [ ] T008 Build mg_core_tests through the build token and run `core.harmony.accompany_key_change`, `core.harmony.harmonize_key_change` and `backlog.cap_0180.ac01_accompaniment_follows_played_tempo` through the test token (quickstart.md)
- [ ] T009 Run the interface-index check (no new schema, command or tool expected: 0 defects) and `mg_repo_check cmake-script-policy`

## Dependencies

T001, T002 → T003 → T004..T007 → T008 → T009. US1 and US2 share one test file, so they run in order.

## Parallel opportunities

None worth splitting: one source file and one test file.

## Implementation strategy

MVP is US1 plus US2 together (the acceptance needs both); one commit per phase.
