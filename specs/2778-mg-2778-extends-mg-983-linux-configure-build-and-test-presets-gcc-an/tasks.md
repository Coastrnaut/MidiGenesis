# Tasks: MG-2778 macOS deployment target in the macos-base preset (extends MG-983)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/deployment-target-check.md, quickstart.md
**Tests**: the feature is two tests; planted copies are built inside them.

## Phase 1: Setup

- [X] T001 Record the base: `git diff main -- CMakePresets.json` is empty and the preset list (19 configure presets, `macos-base` 26.0) in specs/2778-mg-2778-extends-mg-983-linux-configure-build-and-test-presets-gcc-an/RESUME.md

## Phase 2: Foundational

- [X] T002 Write the script skeleton tests/governance/portability/macos_deployment_target_test.cmake: first line `cmake_minimum_required(VERSION 3.25)`, header citing docs/lab/macos.md:243 (MAC-PKG-001) and MG-983, usage check of ROOT, WORK and PART (`ac01` or `ac02`), helpers to find a configure preset by name, read `inherits` (string or list) and decide the macOS set ("own Darwin condition, or chain reaches one"), and one `_judge(<json> <part> <out_reason>)` that returns the first refusal reason or empty (a JSON parse error of the file is itself a refusal reason, spec Edge Cases)

## Phase 3: User Story 1 - the value (P1)

**Independent test**: `-DPART=ac01` passes on the repository file and refuses its 4 planted copies.

- [X] T003 [US1] Implement the ac01 rule in tests/governance/portability/macos_deployment_target_test.cmake: `macos-base` exists, sets `CMAKE_OSX_DEPLOYMENT_TARGET` matching `MAJOR.MINOR[.PATCH]` with MAJOR >= 26, and its description contains the value
- [X] T004 [US1] Build the 4 ac01 planted copies in WORK with `string(JSON SET/REMOVE)`: key removed (MG-983 passed state), value `latest`, value `14.4`, description without the value; each must be refused, else `FAIL ac01: planted '<label>' was accepted`; then judge the real file and print `backlog.r8_505.ac01: OK (macos-base CMAKE_OSX_DEPLOYMENT_TARGET <value>, 4 planted refused)`

## Phase 4: User Story 2 - the reach (P1)

**Independent test**: `-DPART=ac02` passes on the repository file and refuses its 4 planted copies.

- [X] T005 [US2] Implement the ac02 rule: every macOS preset reaches `macos-base` through `inherits`; no macOS preset other than `macos-base` sets the key (not even the same value); no non-macOS configure preset sets it
- [X] T006 [US2] Build the 4 ac02 planted copies: `macos-appleclang` sets "", `macos-appleclang-core` sets the same value, a new preset `macos-planted` with its own Darwin condition and no `macos-base` in its chain, `windows-msvc` sets the key; each refused; then judge the real file and print `backlog.r8_505.ac02: OK (<n> macOS presets reach macos-base: <names>; <m> other presets clear, 4 planted refused)`
- [X] T007 [US1] [US2] Register `backlog.r8_505.ac01` and `backlog.r8_505.ac02` in tests/governance/CMakeLists.txt (one foreach block after the MG-2766 block: `-DROOT`, `-DWORK=${CMAKE_BINARY_DIR}/governance/<name>`, `-DPART`), LABELS governance, TIMEOUT 120, PASS_REGULAR_EXPRESSION on the OK line, FAIL_REGULAR_EXPRESSION `(^|\n)FAIL `

## Phase 5: Polish

- [X] T008 Run quickstart steps 1 and 3 by hand (script mode, no build) and `mg_repo_check cmake-script-policy --root <slot>` -> OK
- [X] T009 Re-run `cmake --preset windows-msvc-ninja`, then through the test token `ctest --preset agent-ninja-release -R "^backlog\.r8_505\.ac0[12]$"` -> 2/2; confirm `git diff main -- CMakePresets.json src .github` is empty; delete RESUME.md

## Dependencies

T001 -> T002 -> (T003 -> T004) and (T005 -> T006) -> T007 -> T008 -> T009. US1 and US2 share one file, so not parallel.

## Implementation strategy

MVP is US1 (ac01). US2 adds the reach in the same script.

## Phase 6: Convergence

- [ ] T010 Make a real file that is not valid JSON fail with the parse message of `_judge` (checked before the `macos-base` lookup) in tests/governance/portability/macos_deployment_target_test.cmake, instead of "the preset is missing", per spec Edge Cases (partial)
- [ ] T011 Name the two registration side files (tests/r6/end_user_paths/honesty-reasons.json entry `macos-deployment-target-mg2778`, two rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv) in plan.md's Source Code list through a wording note in RESUME-free form, i.e. record them in this tasks file only, since plan.md is not edited after converge, per plan: Project Structure (unrequested; required by governance.r6_test_honesty and governance.gate_core_step_dropped_list)
