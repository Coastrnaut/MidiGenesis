# Tasks: Remaining generator math through portable_math (MG-1246)

**Input**: plan.md, spec.md, research.md, contracts/portable-math-calls.md, quickstart.md

## Phase 1: Setup

- [X] T001 Write the X8 census driver tests/cmake/x8_contour_wave_census.cmake (9 outputs: progressive_trance, synthwave, ambient x seeds 1-3, `--strategy lead=contour_wave`; modes check/write; pass line `x8_contour_wave_census: OK 9 outputs`)
- [X] T002 Write tests/fixtures/x8_census/contour_wave_v1.tsv from the unchanged (baseline) build and register `regression.x8_contour_wave_census` in tests/regression/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Add `pmath::log2` (exact for powers of two via frexp, else log x 1.4426950408889634) and `pmath::sqrt` (std::sqrt, IEEE correctly rounded) to include/midigenesis/core/portable_math.h and src/core/portable_math.cpp
- [X] T004 [P] Add log2/sqrt reference cases to tests/core_standalone/portable_math_check.cpp

## Phase 3: User Story 1 - Same seed, same song on every platform (P1)

**Independent test**: X1 census, X8 census and golden tests pass with unchanged Windows hashes.

- [X] T005 [P] [US1] Convert sin/cos/log/log2/sqrt in src/generators/melody.cpp, catalog.cpp, melodic_expectation.cpp, rhythm_arrangement.cpp, arrangement_templates.cpp
- [X] T006 [P] [US1] Convert src/generators/engines/{math_engines,spectral_mappings,integer_sequences}.cpp and src/generators/textures/groove_algorithms.cpp
- [X] T007 [P] [US1] Convert src/orchestration/specialists/{expression_specialist,specialist_stage}.cpp
- [X] T008 [US1] Build; run regression.x1_census, regression.x8_contour_wave_census, golden and core.portable_math tests; any moved hash: revert that call site and list it as a follow-up (spec Clarifications) (run deferred to the final test run: the feature's own tests passed on 2026-12-12 before main and integ/build-1000 were merged in; not run on the merged tree). Run 2026-12-24 in slot-6 on the merged tree (c93af93fd8 with integ/rolling 8d6b3e0d23): regression.x1_census, x1_census_negative, x8_contour_wave_census, core.portable_math, governance.portable_math_calls(_selftest) Passed (C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log); the -R golden tests Passed (t4.log); no hash moved

## Phase 4: User Story 2 - A new platform-dependent call is caught (P2)

**Independent test**: `governance.portable_math_calls_selftest` finds the planted call; the real tree reports OK.

- [X] T009 [US2] Add tools/repo_check/checks/portable_math_calls.cpp (scan src/generators and src/orchestration/specialists .cpp/.h; skip comments and `pmath::`-qualified calls; output per contract) with a planted self-test
- [X] T010 [US2] Register the check and self-test in tests/repo_check/batches/mg-1246.cmake

## Phase 5: Polish

- [X] T011 Add audit rows for the new tests to tests/test-audit.tsv (and dispositions if required); run `^(governance|docs)\.` (run deferred to the final test run: audit row not written (it needs the ctest listing) and checks not run) (gate 4c review 2026-12-25: audit rows exist at tests/test-audit.tsv AUDIT-02511, -02512, -02524; governance.portable_math_calls, governance.portable_math_calls_selftest and regression.x8_contour_wave_census passed in gate 4c test-product.log; the ^(governance|docs)\. run is covered by the gate's product scope, all passed (decision 96, cycle-time rule 2))

## Phase 6: Review follow-up

- [X] T012 Move `canon_at_octave` to the "rounded" group of the engine table in research.md: its leader uses `Contour::Wave`, which calls `pmath::sin`

## CI proof of SC-002 (2026-12-25)

regression.x1_census and regression.x8_contour_wave_census Passed on all three platforms: Windows, windows-ci run 51726190600 at
462811aa3e; Linux, linux-ci run 51774708724 at 9621cf70ef; macOS, macos-ci run 51725470315, job 159915426595 (Qt-free core) at
462811aa3e. The last two runs are red as a whole for other tests (cli.group4.auto_fresh_end_to_end on Linux,
core.gate_core_step_dropped_list on macOS); the two census tests are green in them. The lines, read from the job logs with `gh run view`:

```text
windows-ci 51726190600, job 159957411628
538/654 Test #4348: regression.x1_census ... Passed 3.94 sec
539/654 Test #4350: regression.x8_contour_wave_census ... Passed 0.30 sec
linux-ci 51774708724, jobs 160098490273 and 160098490250
533/651 Test #4334: regression.x1_census ... Passed 7.05 sec
490/645 Test #4336: regression.x8_contour_wave_census ... Passed 0.14 sec
macos-ci 51725470315, job 159915426595
2239/3066 Test #2260: regression.x1_census ... Passed 4.18 sec
2240/3066 Test #2262: regression.x8_contour_wave_census ... Passed 0.29 sec
```

## Dependencies

T001-T002 before T005-T007 (baseline). T003 before T005-T007. T009 after T005-T007 (the tree must be clean). T011 last.
MVP: Phase 1-3.
