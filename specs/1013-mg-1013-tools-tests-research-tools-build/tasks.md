# Tasks: Tools, tests and research-tools build option split (MG-1013)

**Input**: `specs/1013-mg-1013-tools-tests-research-tools-build/` (plan.md, spec.md, research.md, data-model.md,
contracts/build-options.md, quickstart.md)

**Tests**: requested (constitution V; spec FR-005..FR-010): every check is written first and shown failing on its
planted defect or on the missing option before the change it guards.

## Phase 1: Setup

- [X] T001 Confirm the branch contains MG-1006 (merge c5350d94b) and that `mg_repo_check dep-graph` is built in build/windows-msvc-ninja/Release; TEMP is C:\GIT\MidiGenesis-tmp\mg-1011-1014-buildci

## Phase 2: Foundational (tests first)

- [X] T002 Register the four checks in tests/build.cmake (`build.core_only`, `build.oracle_warnings`, `build.incremental_graph`, `build.option_split_fp`; each with `-DWORK=<binary dir>/<name>`, SOURCE, CXX, GENERATOR, MAKE_PROGRAM and REPO_CHECK where needed; PASS_REGULAR_EXPRESSION on the OK line, SKIP_REGULAR_EXPRESSION "SKIPPED:", TIMEOUT 900)

## Phase 3: User Story 1 - Tools without the test tree (P1)

- [X] T003 [US1] Write the option part of tests/cmake/core_only_test.cmake: configure-only runs that require the refusals of contracts/build-options.md ("MIDIGENESIS_BUILD_TESTS needs MIDIGENESIS_BUILD_TOOLS", "... needs MIDIGENESIS_BUILD_RESEARCH_TOOLS") and the research-tools-off target set (mg_evidence and mg_evidence_poll absent, mg_ledger present); run it and record it fails before T004
- [X] T004 [US1] Add `option(MIDIGENESIS_BUILD_TOOLS ... ON)` and `option(MIDIGENESIS_BUILD_RESEARCH_TOOLS ... ON)` and the FATAL_ERROR refusals to CMakeLists.txt; move `add_subdirectory(tools)` out of the tests block under `if(MIDIGENESIS_BUILD_TOOLS)` at the same position (before tests/)
- [X] T005 [US1] Put `add_subdirectory(evidence)` under `if(MIDIGENESIS_BUILD_RESEARCH_TOOLS)` in tools/CMakeLists.txt

## Phase 4: User Story 2 - Core-only build (P1)

- [X] T006 [US2] Add the core-only part of tests/cmake/core_only_test.cmake: Qt OFF, tests OFF, `-DCMAKE_DISABLE_FIND_PACKAGE_Python3=ON -DCMAKE_DISABLE_FIND_PACKAGE_Python=ON` in WORK/a and WORK/bb-second; target sets from the CMake file API codemodel (query written before configure); require mg_core, mg_ledger, mg_repo_check, mg_evidence; refuse mg_*_tests and test_* targets; each artifact path under its own binary dir
- [X] T007 [US2] Add the docs-absent run: copy CMakeLists.txt, CMakePresets.json, cmake/, include/, src/, tools/, plugins/, tests/oracles/ into WORK/src-nodocs; configure; every docs/ path in the output must start with a pending entry (`docs/lab/engineering/rounds/round3/design/tokens.json`, `docs/lab/engineering/rounds/round3/design/icons/`); print `pending docs read: <path>`
- [X] T008 [US2] Add FULL=ON mode: build mg_core, mg_ledger, mg_evidence in both dirs and run each tool's usage/self check (documented exit code: mg_evidence 0, mg_ledger 2, spec US2 scenario 3); not registered by default

## Phase 5: User Story 3 - Oracle warnings (P2)

- [X] T009 [US3] Write tests/cmake/oracle_warnings_test.cmake: planted project in WORK including cmake/MidiGenesisOracles.cmake with WARNINGS_AS_ERRORS ON; oracle_warn.cpp (unused local) must fail to build with the warning in the log; oracle_clean.cpp must build and its .targets closure has no mg_ item; run it and record it fails before T010/T011
- [X] T010 [US3] Add `mg_apply_warning_flags(target)` to cmake/MidiGenesisCompilerFlags.cmake (MSVC /W4 and /WX when MIDIGENESIS_WARNINGS_AS_ERRORS; GCC/Clang -Wall -Wextra and -Werror); mg_apply_flags unchanged
- [X] T011 [US3] Call the helper from mg_add_oracle_target in cmake/MidiGenesisOracles.cmake (include MidiGenesisCompilerFlags when the function is missing); fix any oracle source warning in tests/oracles/** found by the build (no new suppression)

## Phase 6: User Story 4 - Incremental graph (P2)

- [X] T012 [US4] Write tests/cmake/incremental_graph_test.cmake: planted Ninja project (leaf.cpp/libleaf, shared.h, app_a, app_b, app_c); cases I1-I4 of the contract with hand-written expected sets; G1 graphviz of a configure-only real-tree run (tests OFF) - no target defined under src/ depends on mg_evidence_lib or mg_ledger_lib; G2 `mg_repo_check dep-graph --changed tools/evidence/canonjson.h` on the build's compile_commands.json lists only tools/ targets; SKIPPED when no Ninja/compiler

## Phase 7: User Story 5 - FP flags (P3)

- [X] T013 [US5] Write tests/cmake/option_split_fp_test.cmake: copy the files the r7 scan reads into three planted trees, plant `-ffast-math` in the oracle warning helper, `/fp:fast` in the tools block of CMakeLists.txt and `-Ofast` in the MG-1012 repro block, require tests/governance/r7/fp_flags_test.cmake to fail on each and pass on a clean copy

## Phase 8: Polish & verification

- [X] T014 Run each new script directly (configure-level parts) and record results; run core_only FULL=ON once through the build token for evidence
- [X] T015 Reconfigure and build the slot through the build token; run `^build\.`, `^(governance|docs)\.` and `governance\.(oracle_independence|r7_fp_flags|r8_dep_graph.*)` through the test token (-j 4, --timeout 900); only the 4 known round8/integ failures may fail
- [X] T016 Confirm FR-003: with the CMake file API, compare a default configure of the branch base (git worktree-free: a source copy of the base commit via `git archive` into TEMP) and of the branch head: same target names, and for every non-oracle target the same compile command fragments, defines and link fragments; record the comparison and the evidence list (FR-012)

## Dependencies & Execution Order

T001 -> T002 -> US1 (T003 -> T004 -> T005) -> US2 (T006-T008, same file as T003) ; US3 (T009 -> T010 -> T011),
US4 (T012) and US5 (T013) after US1, independent files -> T014-T016.

## Parallel Example

```text
T009 oracle_warnings_test.cmake | T012 incremental_graph_test.cmake | T013 option_split_fp_test.cmake
```

## Implementation Strategy

MVP = US1 + US2 (tools usable without tests, core-only build checked). US3-US5 add the warning, graph and FP guards.

## Evidence notes (implement)

- T016 (FR-003): default configures (`windows-msvc-ninja`, sccache off) of the base c5350d94b and of the branch head
  (git archive copies under TEMP), CMake file API codemodel: 2178 targets each, same names; after removing backtrace
  index numbers, 2170 targets identical (compile fragments, defines, link and archive fragments) and the 8 oracle
  targets (mg_oracle_*) differ only by the added `/W4 /WX` compile fragments.
- Test-first logs: core_only 15 failures before the options; oracle_warnings failed (unused-variable oracle built)
  before mg_apply_warning_flags; option_split_fp found the MG-1012 regex token (fixed in MG-1012).
- T008/T014: core_only FULL=ON run through the build token: core, mg_ledger and mg_evidence built in both binary dirs
  (a, bb-second) with Qt, tests and Python off; usage lines mg_ledger exit 2, mg_evidence exit 0 in both; `core_only: OK`.
  Direct script runs: oracle_warnings OK, incremental_graph OK (G1 33 product / 8 tool targets, planted link found,
  G2 162 objects all under tools/ or tests/), option_split_fp OK, r7_fp_flags OK.

## Targeted test run (2026-12-09 ~21:18 EST, test token 2/3, log C:/GIT/MidiGenesis-tmp/mg-1011-1014-buildci/ctest-t2.log)

`ctest --preset agent-ninja-release -R "^(build|governance|docs)\." -j 4 --timeout 900`: 371/378 passed. build.ci_signal_policy,
build.repro_manifest, build.core_only, build.oracle_warnings, build.incremental_graph, build.option_split_fp,
governance.r7_fp_flags, governance.oracle_independence and governance.r8_dep_graph_* passed. Failures: the 4 known
round8/integ ones (r6_ledger_lint, r6_spec_frozen_at_gate, round6_migration, temp_leak); governance.r6_test_honesty and
governance.r6_tooling_portable (fixed in 91e809f31 and c32c68502, both re-run and passing); governance.r6_evidence_build_record
(EBR-007 "build input after freeze": every Round 8 branch that changes a build input fails it, including MG-1005/1008
commits from the census group; not fixable on a round8 branch without changing the freeze rule, reported to the lead).

## /speckit-implement validation (2026-12-09)

Process note: the tasks above were carried out before /speckit-implement was invoked for this feature (a slip; every
other step went through its skill). The implement run then validated each task against the code: checklists
requirements 16/16 and build 26/26; options and refusals in CMakeLists.txt, evidence behind its option in
tools/CMakeLists.txt, mg_apply_warning_flags and its oracle call, four check scripts registered in tests/build.cmake and
passing in the targeted run, FR-003 comparison recorded. Fixed during validation: T008 wording now names the documented
usage exit codes (mg_ledger 2) instead of "exit 0"; T013 plants the three flags one at a time on one copied tree
(same coverage as three trees). No code change was needed.

## Phase 9: Convergence

- [X] T017 Extend tests/cmake/option_split_fp_test.cmake with a fourth plant in the research-tools block of tools/CMakeLists.txt (`if(MIDIGENESIS_BUILD_RESEARCH_TOOLS)`), and plant `/fp:fast` or `-ffast-math` (not only `-Ofast`) in the repro block, so every block FR-010 names carries one of the two flags it names per FR-010 (partial)
- [X] T018 Record the justification of two edits outside the plan's file list: cmake/MidiGenesisInstall.cmake (warning text names MIDIGENESIS_BUILD_TOOLS, wording only) and tests/r6/end_user_paths/honesty-reasons.json (governance.r6_test_honesty requires a reason for each new pass-pattern check) per plan: Project Structure (unrequested)

Convergence done: T017 option_split_fp now plants F3 `-ffast-math` in the repro block and F4 `/fp:fast` in the
research-tools block (4 of 4 refused, clean copy accepted; governance.r7_fp_flags on the real tree OK, 637 files).
T018 justification: cmake/MidiGenesisInstall.cmake changed one warning string only (it named MIDIGENESIS_BUILD_TESTS for
mg_repo_check, which now comes from MIDIGENESIS_BUILD_TOOLS); tests/r6/end_user_paths/honesty-reasons.json gained the
four MG-1013 check scripts (plus the MG-1011/1012 ones) because governance.r6_test_honesty requires a reviewed reason for
every pass-pattern test. Neither changes a build output.
