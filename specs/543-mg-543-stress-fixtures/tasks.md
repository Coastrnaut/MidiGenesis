# Tasks: MG-543 Stress fixtures

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/stress-catalog.md](contracts/stress-catalog.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Register sources S752 (LoC SMF format description) and S753 (O'Neill PCG report) in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; notes and provenance in docs/round3/research/stress-fixtures.md

## Phase 2: Foundational (tests first)

- [X] T002 Declare the catalogue API in include/midigenesis/pianoroll/stress.h (kStressMaxNotes = 2'000'000, kStressMaxBars = 1000, kStressTracks = 7, StressCase, stressCatalog, findStressCase, stressTrackCounts, checkStressBounds, makeStressSong, makeStressCase, stressFingerprint) with stub definitions returning errors in src/pianoroll/stress.cpp
- [X] T003 Write tests/core_standalone/stress_fixtures_check.cpp: catalogue names/seeds/sizes ("song160 (543001, 7,000, 160), notes100k (543100, 100,000, 160), notes1m (543999, 1,000,000, 160)"), per-track counts by the formula "floor(notes x w[i] / 100) for i < 6, last = notes - sum; w = 30, 8, 20, 10, 5, 12, 15", exact capacity, ranges (pitch 0..127, velocity 1..127, notes inside the song), recorded fingerprints, determinism, different seed -> different fingerprint, refusals (0 notes, 6 notes, 2,000,001 notes, 0 bars, 1,001 bars, unknown name), stressSong content of MG-430 callers unchanged, SMF export/re-import per-track counts (100k always, 1M in optimized builds), 1M creation <= 10 s in optimized builds; static_assert for the constants
- [X] T004 Register core.stress_fixtures in tests/performance.cmake; red-phase log .autonomy/evidence/MG-543/red-phase.log

## Phase 3: User Story 1 - named cases with known counts (P1) MVP

- [X] T005 [US1] Implement stressCatalog, findStressCase, stressTrackCounts, makeStressCase and stressFingerprint in src/pianoroll/stress.cpp; record the fingerprints in the check from the first run (creation log as evidence)

## Phase 4: User Story 2 - bounded creation (P1)

- [X] T006 [US2] Implement checkStressBounds and makeStressSong (bounds before allocation) in src/pianoroll/stress.cpp
- [X] T007 [US2] tests/tools/stress_fixture_tool.cpp `list` and `measure [--reps N]` (creation p50/max ms per case, peak working set, fingerprint, CPU and load); CTest perf.stress_fixture_tool_list (smoke)

## Phase 5: User Story 3 - usable outside the tests (P2)

- [X] T008 [US3] stress_fixture_tool `write CASE FILE [--overwrite]` (SMF; exit 3 for an existing FILE, untouched); CTest perf.stress_fixture_tool_write and perf.stress_fixture_tool_refuses_existing

## Phase 6: Polish

- [X] T009 Run `stress_fixture_tool measure --reps 5` natively; save .autonomy/evidence/MG-543/measure.log; summarize in docs/round3/research/stress-fixtures.md
- [X] T010 Release build -j 16, targeted ctest (stress, pianoroll, perf), Qt-free core build + core ctest; .autonomy/evidence/MG-543/verification.log

## Dependencies

T002-T004 before T005-T008; T005-T006 before T007-T009. MVP: US1.

## Real-validation (owner, optional)

Opening a written `.mid` in an external DAW is optional owner validation; not claimed here.

## Phase 7: Convergence

- [X] T011 Exercise `write CASE FILE --overwrite` on an existing file in tests/perf/stress_fixture_write.cmake (file replaced, exit 0) per FR-006 (partial)
- [X] T012 Name the refusal check in tests/perf/stress_fixture_write.cmake as part of perf.stress_fixture_tool_write (T008 named a separate perf.stress_fixture_tool_refuses_existing test) per US3 (partial)
