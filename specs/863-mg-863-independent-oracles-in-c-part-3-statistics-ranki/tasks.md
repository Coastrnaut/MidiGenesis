# Tasks: Independent oracles in C++, part 3: statistics, ranking and small oracles

**Input**: Design documents from `specs/863-mg-863-independent-oracles-in-c-part-3-statistics-ranki/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/oracle-cli.md, quickstart.md
**Tests**: required (test-first): `governance.oracle_independence`, `governance.r6_oracle_stats_parity`; the seven
switched checks stay green.

## Phase 1: Setup

- [X] T001 Record the CTest name list before the change: `ctest --preset windows-msvc-release -N` into `.autonomy/evidence/MG-863/ctest-names-before.txt`
- [X] T002 Record the Python oracles' reference outputs (math, Euclid fixed list, xoshiro seeds 0/1/2026) and the study/validity dataset listings from the Python generators into `.autonomy/evidence/MG-863/python-*.log` (scratch listing script outside the repository)

## Phase 2: Foundational (blocking)

- [X] T003 Write the failing parity test first: `tests/oracles/stats/StatsParity.cmake` (cases 1-8 of plan D3) and `tests/oracles/stats/parity-baseline.json`; register `governance.r6_oracle_stats_parity` in `tests/oracles/stats/Register.cmake`, included from `tests/oracles/CMakeLists.txt`; require `mg_oracle_stats` in the real list in `tests/oracles/OracleIndependenceTest.cmake`; run both and record the red result in `.autonomy/evidence/MG-863/red-phase.log`
- [X] T004 [P] Python emulation helpers `tests/oracles/stats/pyrandom.h`, `tests/oracles/stats/pyrandom.cpp` (MT19937 init_by_array, random(), getrandbits, randint) and `tests/oracles/stats/pyfmt.h`, `tests/oracles/stats/pyfmt.cpp` (repr, round, %.Nf)
- [X] T005 Oracle skeleton `tests/oracles/stats/main.cpp` (dispatch, exit codes 0/1/2, plan file writer) and `mg_add_oracle_target(mg_oracle_stats ...)` in `tests/oracles/stats/Register.cmake` (sources include `tests/oracles/metric_family/json.cpp`)
- [X] T006 Driver `tests/oracles/stats/StatsSteps.cmake` (step runner) and `tests/oracles/stats/StatsOracle.cmake` (plan, steps, check)

## Phase 3: User Story 1 - statistics and ranking oracles (P1)

**Goal**: the four statistics checks run the C++ oracle with the same cases and verdicts.
**Independent test**: `ctest -R "^oracle\.(metric_calibration|multiobjective_ranking|study_statistics|validity_statistics)$"` and parity cases 1-4.

- [X] T007 [US1] Calibration oracle (plan, check, `--perturb <style>/<metric>:<field>:<delta>`) in `tests/oracles/stats/stats.cpp`
- [X] T008 [US1] Ranking oracle (plan, check, `--perturb <policy>/<id>:front:<delta>`) in `tests/oracles/stats/stats.cpp`
- [X] T009 [US1] Study-statistics oracle (seeded datasets, exact enumeration, Holm, `--perturb <index>:<field>:<delta>`) in `tests/oracles/stats/stats.cpp`
- [X] T010 [US1] Validity-statistics oracle (seeded datasets, Spearman, Kendall tau-b, Krippendorff alpha, `--perturb`) in `tests/oracles/stats/stats.cpp`
- [X] T011 [US1] Parity: dataset listings C++ vs Python equal; run Python and C++ side by side on the current tree and on the planted cases (Python through a scratch wrapper tool); record verdicts in `.autonomy/evidence/MG-863/parity.md`
- [X] T012 [US1] Switch the four registrations to `tests/oracles/stats/Register.cmake` and delete `tests/oracles/calibration_oracle.py`, `ranking_oracle.py`, `study_stats_oracle.py`, `validity_stats_oracle.py` in the same commit (old lines removed from `tests/governance/CMakeLists.txt`)

## Phase 4: User Story 2 - song, reference-song and small oracles (P1)

**Goal**: `oracle.song_fit`, `e2e.reference_song`, `oracle.rng_reference` run C++; math and Euclid text checked.
**Independent test**: `ctest -R "^(oracle\.song_fit|e2e\.reference_song|oracle\.rng_reference)$"` and parity cases 5-7.

- [X] T013 [P] [US2] Song-fit oracle (plan with `--lab`/`--only`, fit reference reimplementation, product comparison, probe, `--perturb <song>/<track>/<key>:<delta>`) in `tests/oracles/stats/songfit.cpp`
- [X] T014 [P] [US2] Reference-song oracle (SMF meta of track 1, JSON, RIFF WAV) in `tests/oracles/stats/refsong.cpp`
- [X] T015 [P] [US2] Math, Euclid and xoshiro oracles in `tests/oracles/stats/small.cpp`
- [X] T016 [US2] Parity: side-by-side runs (song fit full and planted, reference song real and planted bundle, math/Euclid/xoshiro text) appended to `.autonomy/evidence/MG-863/parity.md`
- [X] T017 [US2] Switch `oracle.song_fit`, `e2e.reference_song`, `oracle.rng_reference` to `tests/oracles/stats/Register.cmake` and delete `song_fit_oracle.py`, `reference_song_check.py`, `math_oracle.py`, `euclid_oracle.py`, `xoshiro_oracle.py` in the same commit (old lines removed from `tests/oracles/CMakeLists.txt`, `tests/mgl/CMakeLists.txt`, `tests/governance/CMakeLists.txt`)

## Phase 5: User Story 3 - independence, Python-free folder, stable names (P2)

**Goal**: independence passes with `mg_oracle_stats`; no `.py` of this feature remains; names unchanged but one added.
**Independent test**: `ctest -R "^governance\.oracle_independence$"`; name diff.

- [X] T018 [US3] Run `governance.oracle_independence` green with `mg_oracle_stats` listed; record the log
- [X] T019 [US3] Update the oracle path references in `docs/metrics/calibration.md`, `docs/metrics/ranking.md`, `docs/lab/engineering/protocol/human-study/README.md` and the comment in `tests/unit/test_math.cpp`
- [X] T020 [US3] Record `ctest -N` after into `.autonomy/evidence/MG-863/ctest-names-after.txt` and the diff (exactly `governance.r6_oracle_stats_parity` added) into `ctest-names.diff`; list `tests/oracles/*.py` into the evidence

## Phase 6: Polish

- [X] T021 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.oracle_independence|governance\.r6_oracle_stats_parity)"` gives Total Tests: 2
- [X] T022 Run the named tests plus the seven switched checks in windows-msvc-release; core-release build and tests skipped (B6, the gate covers them)
- [X] T023 Merge main, Release build, full Release ctest (`-j 8`, below normal); rerun load timeouts alone; record counts
- [X] T024 Write `.autonomy/evidence/MG-863/evidence.md` (commands, exit codes, log sha256, revision) including a scan of `tests/oracles/stats/` showing no `windows.h`, `cmd` or `powershell` (FR-010); confirm checklists have 0 unchecked items
- [X] T025 Final report (P9)

## Dependencies

Setup (T001-T002) -> Foundational (T003-T006) -> US1 (T007-T012) and US2 (T013-T017) independent of each other ->
US3 (T018-T020) -> Polish. T012 needs T011; T017 needs T016.

## Parallel examples

- T004 alongside T005/T006 (different files).
- T013, T014, T015 in parallel (separate source files).

## Implementation strategy

MVP = US1 (four statistics oracles, the largest risk); then US2; US3 closes the feature.

## Phase 7: Convergence

- [ ] T026 Correct the `math` row of contracts/oracle-cli.md to "the eight reference lines" (the output matches the former oracle and the parity baseline) per plan: contract (contradicts)
