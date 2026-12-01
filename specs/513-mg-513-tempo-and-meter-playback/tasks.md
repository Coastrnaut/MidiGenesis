# Tasks: MG-513 Tempo and meter playback

**Input**: spec.md, plan.md, data-model.md, contracts/time.md, research.md
**Tests**: Required (test-first). The red-phase log goes to `.autonomy/evidence/MG-513/red-phase-build.log`.

## Phase 1: Setup

- [X] T001 Write the research note `docs/round3/research/mg-513-tempo-and-meter-playback.md`; S481 now also informs MG-513 and S085 is cited at bibliographic level (`docs/research/sources.json`, `source-register.md`)

## Phase 2: Foundational (fixtures and tests first)

- [X] T002 [P] Author `tests/fixtures/tempo_map/reference_v1.json` by hand: cases `constant_120_ppq480`, `tempo_step_120_60_ppq480`, `meters_4_4_7_8_3_4_ppq480`, `odd_tempo_ppq96` (micros 476190, non-beat tempo change), `ppq960_many_changes`, each with probes (`tick`, `us_num`, `us_den`, `pos`) and inverse probes (`us`, `tick`)
- [X] T003 [P] Write the independent oracle `tests/oracles/tempo_map_oracle.py` (Python `fractions`, no project imports) that recomputes every expected value and checks the floor inverse; register `oracle.tempo_map` in `tests/CMakeLists.txt` (`tempo_map_oracle: OK`). Add a negative self-check: a mutated expectation must be reported
- [X] T004 [P] Write `tests/unit/test_tempo_position.cpp`: fixture probes (exact µs, position text, inverse), round trip over 20 bars for every case, invalid positions (`time.bad_position`), negative tick throws, overflow refusal, the double-path difference below 1 µs, `formatPosition`/`parsePosition`, and `renderOnsetFollowsTempoMap` (one note after 120→60 BPM, no sample before the exact onset, sound within 50 samples)
- [X] T005 [P] Write the Qt-free `tests/core_standalone/tempo_position_check.cpp` and register `core.tempo_position_standalone`
- [X] T006 [P] Add `musicalPositionFollowsMap` to `tests/qt/test_transport_service.cpp` (seek to the exact time of bar 3 in a variable-tempo song gives `3.1.0`; `describe()` contains it)
- [X] T007 Build, and record the red phase in `.autonomy/evidence/MG-513/red-phase-build.log`

## Phase 3: User Story 1 - Exact conversion (P1)

- [X] T008 [US1] Implement `MusicalPosition`, `formatPosition`, `parsePosition` and the `TimeMap` additions in `include/midigenesis/core/time.h` and `src/core/time.cpp`; positions obey "bar 0-based, >= 0", "beat < numerator", "0 <= tick < ticksPerBeat(bar)"; existing functions stay untouched

## Phase 4: User Story 2 - Transport position (P1)

- [X] T009 [US2] Store the loaded `TimeMap` at claim in `src/qt/transport.cpp`, and add `musicalPosition()`; `describe()` appends `bar.beat.tick`

## Phase 5: User Story 3 - Render onset (P2)

- [X] T010 [US3] Make `renderOnsetFollowsTempoMap` pass with the existing renderer (no renderer change expected; if it fails, fix the onset computation without changing outputs for constant-tempo pieces)

## Phase 6: Polish

- [X] T011 Light checks (Release build, targeted ctest including `test_core_model`, `test_export`, `regression.*`, `oracle.*`; core preset), plus arch/research checks, logs and README in `.autonomy/evidence/MG-513/`; commit

## Dependencies

T001 → T002..T006 [P] → T007 → T008 → T009 → T010 → T011.

## Parallel examples

T002..T006 touch separate files (fixture, oracle, unit test, core check, transport test) and can be written together.

## Implementation strategy

MVP = US1 (exact conversion plus fixtures and oracle, the acceptance gate). US2 is a thin transport addition, and US3 is a verification on the existing renderer. Real listening is owner-pending and not part of these tasks.
