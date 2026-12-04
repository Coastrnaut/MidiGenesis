# Tasks: Independent oracles in C++, part 1: metric families and the independence rule (MG-843, R6-267)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/oracle-cli.md, quickstart.md
**Tests**: required (test-first). Named tests: `governance.oracle_independence`, `governance.r6_oracle_metric_family_parity`;
kept name: `oracle.metric_families`.

## Phase 1: Setup

- [X] T001 Record the CTest name list before the change: `ctest --preset windows-msvc-release -N` to .autonomy/evidence/MG-843/ctest-names-before.txt
- [X] T002 Record the Python oracle baseline on the current tree (exit code, summary line, defect lines) with `python -I tests/oracles/metric_family_oracle.py <mg_core_tests> --program metric_tool` into .autonomy/evidence/MG-843/python-current.log

## Phase 2: Foundational

- [X] T003 Create cmake/MidiGenesisOracles.cmake: `mg_add_oracle_target(<name> SOURCES ... [LIST <list>] [EXCLUDE_FROM_ALL])`, deferred writer of `${CMAKE_BINARY_DIR}/oracles/<list>.targets` (target, links = configure-time closure of LINK_LIBRARIES/INTERFACE_LINK_LIBRARIES, includes = $<TARGET_PROPERTY:t,INCLUDE_DIRECTORIES>, sources absolute, source_dir) via file(GENERATE); portable (no cmd/powershell)
- [X] T004 Create tests/oracles/planted/planted_oracle.cpp and register planted targets `mg_oracle_planted_link` (links mg_core) and `mg_oracle_planted_include` (product include directory), EXCLUDE_FROM_ALL, LIST planted, in tests/oracles/CMakeLists.txt

## Phase 3: User Story 2 - An oracle that links product code is caught (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^governance\.oracle_independence$"`

- [X] T005 [US2] Write the test driver tests/oracles/OracleIndependenceTest.cmake and register `governance.oracle_independence` (PASS_REGULAR_EXPRESSION `oracle independence test: real list clean, 3/3 planted cases detected`) in tests/oracles/CMakeLists.txt; it must fail before T006 exists (US2 scenarios 1-4: real list clean and non-empty with mg_oracle_metric_family, planted link detected naming mg_core, planted include detected, empty list fails)
- [X] T006 [US2] Implement cmake/OracleIndependence.cmake (cmake -P, -DLIST -DROOT): defects for `^mg_` links, include dirs containing include/midigenesis, providing a midigenesis/ subdirectory or under ROOT/src, sources/headers including midigenesis/ or src/ paths, empty or missing list; success line `oracle independence: <n> targets, 0 defects`

## Phase 4: User Story 1 - The metric oracle runs as C++ and still catches every disagreement (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^(oracle\.metric_families|governance\.r6_oracle_metric_family_parity)$"`

- [X] T007 [US1] Write tests/oracles/metric_family/parity-baseline.json from T002 (checked, fixtures) and register `governance.r6_oracle_metric_family_parity` (PASS_REGULAR_EXPRESSION `oracle metric family parity: 5/5 cases`) in tests/oracles/CMakeLists.txt; fails before T008-T012 exist (US1 scenarios 1, 3, 4, 5 and unreadable input)
- [X] T008 [P] [US1] Own JSON reader in tests/oracles/metric_family/json.h and json.cpp (standard library only)
- [X] T009 [P] [US1] Own 16-bit PCM WAV read/write in tests/oracles/metric_family/wav.h and wav.cpp
- [X] T010 [US1] Note metric families (pitch, interval, harmony.ext, voice, tension, rhythm.ext, groove, texture, form, development, expressive) and audio descriptors with own FFT in tests/oracles/metric_family/families.h and families.cpp, ported from the Python oracle only (never from src/)
- [X] T011 [US1] Analytic clips with closed forms, diversity, adherence and localization checks, comparisons and counters in tests/oracles/metric_family/checks.cpp
- [X] T012 [US1] `plan` and `check` subcommands (--perturb, --flip-unknown; exit 0/1/2) in tests/oracles/metric_family/main.cpp; target `mg_oracle_metric_family` via mg_add_oracle_target in tests/oracles/CMakeLists.txt
- [X] T013 [US1] Driver tests/oracles/metric_family/MetricFamilyOracle.cmake (MODE run|parity; execute_process per plan step with TIMEOUT, fail naming the step)
- [X] T014 [US1] Side-by-side parity: run the Python oracle and the C++ oracle on the current tree and on the planted cases (beyond tolerance 1e-6, within tolerance 1e-12, unknown flip on c_major_song pitch.range_semitones; Python through a scratch wrapper tool) and record both verdicts in .autonomy/evidence/MG-843/parity.md

## Phase 5: User Story 3 - Test names and coverage stay stable (P2)

- [X] T015 [US3] In one commit: register `oracle.metric_families` with the C++ driver (MODE run, PASS_REGULAR_EXPRESSION `fixtures, 0 mismatches`, TIMEOUT 600, outside Python3_FOUND) in tests/oracles/CMakeLists.txt, remove the old registration from tests/governance/CMakeLists.txt, delete tests/oracles/metric_family_oracle.py, update the comment in tests/tools/metric_tool.cpp
- [X] T016 [US3] Record `ctest --preset windows-msvc-release -N` after the change and the diff (exactly the two added names) in .autonomy/evidence/MG-843/ctest-names-after.txt and ctest-names.diff

## Phase 6: Polish and evidence

- [X] T017 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.oracle_independence|governance\.r6_oracle_metric_family_parity)"` gives Total Tests: 2
- [X] T018 Run the named tests and oracle.metric_families in windows-msvc-release (belownormal, -j 8); core-release build and tests skipped in the slot (B6, the gate covers them)
- [X] T019 Merge main (committed at once), Release build, full Release ctest -j 8; record logs
- [X] T020 Write evidence under .autonomy/evidence/MG-843/ (commands, exit codes, log sha256, revision); confirm checklist count 0 in specs/843-mg-843-independent-oracles-in-c-part-1-metric-families/checklists/
- [ ] T021 Final report (P9)

## Dependencies

- T001-T002 before T014/T015 (baseline needs the Python file). T003-T004 before T005-T006. T005 before T006 (test-first).
- T007 before T008-T013. T008, T009 parallel. T010-T013 sequential. T014 before T015 (parity before deletion).
- US2 and US1 independent after Phase 2; US3 after US1.

## Parallel examples

- T008 json and T009 wav (disjoint files).

## Implementation strategy

MVP = US2 + US1 (independence and C++ oracle), then US3 (switch and delete), then evidence.
