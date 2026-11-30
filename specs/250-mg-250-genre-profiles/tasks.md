# Tasks: MG-250 Genre profiles

**Input**: Design documents from `specs/250-mg-250-genre-profiles/` (spec, plan, research, data-model, contracts, quickstart)
**Tests**: Required (constitution V, test-first). Tests are written before the header/implementation exists and the red build is recorded.

## Phase 1: Setup

- [X] T001 Record the before-count (10 historical presets, no other registry) in specs/250-mg-250-genre-profiles/research.md (FR-002, SC-001)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/unit/test_genre_profiles.cpp against the contract in contracts/genre-profiles-api.md: catalog count >= 50, >= 40 new, historical first (FR-001, FR-002)
- [X] T003 Record the red build (missing header) in .autonomy/evidence/MG-250/red-phase-build.log (constitution V)

## Phase 3: User Story 1 - documented catalog (P1)

**Independent test**: list profiles, check fields, counts and family minimums.

- [X] T004 [US1] Add the API header include/midigenesis/generators/genre_profiles.h ("GenreProfile" fields per data-model.md: "40 <= tempoMin <= tempoDefault <= tempoMax <= 200", "numerator 2..12, denominator 4 or 8", families "electronic, acoustic, jazz, classical, ambient, experimental, popular") (FR-001)
- [X] T005 [US1] Implement src/generators/genre_profiles.cpp: historical wrappers over genrePresets() and 42 new profiles (electronic 10, acoustic 6, jazz 7, classical 7, ambient 4, experimental 6, popular 2) using existing engines only (FR-001, FR-002, FR-003)
- [X] T006 [US1] Test documentation completeness per profile (feel, harmony, sources, styleTargets >= 3, engines registered, instruments known, form parses, grammar in the six names, groove exists) in tests/unit/test_genre_profiles.cpp (FR-001)
- [X] T007 [US1] Test per-family minimum of 4 new profiles for the six required families in tests/unit/test_genre_profiles.cpp (FR-002)

## Phase 4: User Story 2 - bounded deterministic generation (P1)

- [X] T008 [US2] Add the findPreset fallback to new profiles in src/generators/song.cpp and profileRequest() in src/generators/genre_profiles.cpp (FR-003)
- [X] T009 [US2] Test every new profile composes for seeds 1 and 2 in its metre: validation clean, bars == form total <= 2048, metre/tempo equal, tracks == roles and non-empty, pitch 0..127, velocity 1..127, MIDI round trip, < 20 s each, in tests/unit/test_genre_profiles.cpp (FR-004)
- [X] T010 [US2] Test same seed -> identical SMF bytes and seeds 1 vs 2 -> different bytes in tests/unit/test_genre_profiles.cpp (FR-004)

## Phase 5: User Story 3 - distinctness (P1)

- [X] T011 [US3] Implement genreDescriptor()/descriptorHamming() in src/generators/genre_profiles.cpp (12 fields per data-model.md) (FR-005)
- [X] T012 [US3] Independent oracle: recompute the 12 fields in the test from raw preset fields, compare with the library, require Hamming >= 4 for pairs involving a new profile (historical-only exception pinned), print the minimum and closest pairs, unique ids and names, in tests/unit/test_genre_profiles.cpp (FR-005)

## Phase 6: User Story 4 - rights, history, errors (P1)

- [X] T013 [US4] Test forbidden phrases ("in the style of", "sounds like", "authentic", "artist", "cover of", "inspired by") absent from all profile text, in tests/unit/test_genre_profiles.cpp (FR-006)
- [X] T014 [US4] Test genrePresets() still has the 10 historical ids in order and the catalog's historical entries equal them field by field; unknown id fails song.unknown_preset (FR-007)

## Phase 7: Polish & cross-cutting

- [X] T015 [P] Write docs/guides/genre-profiles.md (table of all profiles) and test that every id appears in it (FR-008)
- [X] T016 [P] Append the MG-250 research/provenance section to docs/research/round2-musical-intelligence.md (FR-009)
- [X] T017 Run the targeted tests and the Debug suite locally; record measured timings in .autonomy/evidence/MG-250/notes.txt (SC-002, SC-005)
- [X] T018 Commit feat(mg-250), then run scripts/run-gates.ps1 (8 steps) on a clean tree and commit the evidence (SC-005)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> (T006, T007, T008, T011) -> T009/T010/T012 -> T013/T014 -> T015/T016 -> T017 -> T018.
US1 is the MVP; US2-US4 depend on the catalog from US1.

## Parallel opportunities

T015 and T016 touch different files and can run in parallel; test sections T006/T007/T013/T014 live in one file and are written sequentially.

## Phase 8: Convergence

- [X] T019 Record measured compose timings, distinctness result and Debug suite result in .autonomy/evidence/MG-250/notes.txt per T017/SC-002 (partial)
