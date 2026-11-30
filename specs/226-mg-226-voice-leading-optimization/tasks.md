# Tasks: MG-226 Voice-leading optimization

**Input**: `specs/226-mg-226-voice-leading-optimization/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-226`) and configure `build/windows-msvc`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_voice_leading.cpp` with an independent voicing enumerator and exhaustive sequence oracle (no use of the library optimiser): voicing validity checks per FR-001 ("N distinct pitches ... upper adjacent gaps <= 12, lowest gap <= 19"); oracle equality for the four DP objectives and common-tone on >= 20 small cases each (SC-002); permutation-matching oracle for `movement` and the assignment step (FR-003)
- [X] T003 Add to `tests/unit/test_voice_leading.cpp`: 6 strategies x 5 seeds x 4 valid contexts validity/determinism/seed variety (SC-001); per-strategy signature properties FR-002..FR-007 and the matrix against each other plus `comp_block` and `pad_voice_led` (SC-003); typed errors `voicelead.infeasible` (60-72 register, 4 voices) and `voicelead.no_harmony` (SC-004); pins reproduced or `voicelead.locked` (FR-010); registry contracts; baseline fingerprints (SC-005)
- [X] T004 Record the failing build in `.autonomy/evidence/MG-226/red-phase-build.log`

## Phase 3: User Story 1 - Six voice-leading strategies (P1)

- [X] T005 [US1] Declare `Voicing`, `enumerateVoicings`, `movement`, `Objective`, `sequenceCost`, `optimise`, `registerVoiceLeadingStrategies` in `include/midigenesis/generators/voice_leading.h` per contracts/voice-leading-api.md
- [X] T006 [US1] Implement enumeration (bound 4,000 -> `voicelead.too_large`), movement and exact DP with pins in `src/generators/voice_leading.cpp`
- [X] T007 [US1] Implement chord slots (clipping, register narrowing to 36 semitones), seeded first voicing (best min(12, count)), rendering (velocities 84/76, merged held common tones) and the six strategies in `src/generators/voice_leading.cpp`
- [X] T008 [US1] Append `voicelead::registerVoiceLeadingStrategies(r)` in `src/generators/catalog.cpp`; set `cli.catalog` to `156 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog/fixtures.json` and `docs/catalog/strategies.md` with `catalog_tool`

## Phase 4: User Story 2 - Oracle (P1)

- [X] T009 [US2] Make the oracle tests in `tests/unit/test_voice_leading.cpp` pass; record case counts in `.autonomy/evidence/MG-226/notes.txt`

## Phase 5: User Story 3 - Infeasibility and locks (P2)

- [X] T010 [US3] Make the typed-error and pin tests pass (`voicelead.infeasible`, `voicelead.no_harmony`, `voicelead.locked`) in `src/generators/voice_leading.cpp`

## Phase 6: Polish

- [X] T011 Debug/Release/core builds and CTest with logs, exit codes and test counts in `.autonomy/evidence/MG-226/`
- [X] T012 Commit `feat(mg-226): ...` (no attribution lines)

## Dependencies

T001 -> T002/T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009/T010 -> T011 -> T012. T002 and T003 edit the same file (not parallel).

## Implementation strategy

MVP = enumeration + DP + `vl_shortest_path` with its oracle, then the other five objectives, then errors and pins.

## Phase 7: Convergence

- [X] T013 Record oracle case counts per objective, the `pad_voice_led` overlap finding referenced by `signatureMatrixIsDiagonal` and measured per-strategy timings on the catalog fixture in `.autonomy/evidence/MG-226/notes.txt` per T009 / plan: performance goal (partial)
