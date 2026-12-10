# Tasks: Build and generation timing tooling (MG-1008)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/timing-runner.md
**Tests**: requested (fixture driver first, then runner changes). Timing samples of the product: after the window.

## Phase 1: Setup

- [X] T001 Write the fixture driver tests/governance/r8/build_timing_fixture.cmake (copies tests/repo_check/r6-288/timing-project into WORK, plants a token folder, runs cmake/build_timing.cmake as a child process per scenario, reads `<LABEL>.manifest.json` with string(JSON)); scenarios per US1..US3 and refusals
- [X] T002 Register governance.r8_build_timing_fixture (TIMEOUT 600, label governance, judged by exit code) in tests/repo_check/batches/r8-g2.cmake

## Phase 2: Foundational

- [X] T003 Add helpers to cmake/perf_runner_common.cmake: pr_host_id ("first 16 hex digits of SHA-256 of host name and logical processors"), pr_token_probe (zero-timeout lock tries on existing gate.lock, token-N.lock, test-N.lock), pr_mtime_us, pr_file_sha256

## Phase 3: User Story 1 - comparable clean and warm samples (P1)

- [X] T004 [US1] Allow presets windows-msvc-ninja, timing-ninja-release, linux-gcc, linux-clang, macos-appleclang (refusing each own build tree) in cmake/build_timing.cmake; keep the `unknown preset` text
- [X] T005 [US1] Step `warm-rebuild` (clean untimed and logged, then timed build; failure stops the run) in cmake/build_timing.cmake
- [X] T006 [US1] Manifest writer (`mg.timing_sample/1`; kinds `configure|clean|warm|noop|edit|list|test|generation`; competing state `probed|unknown|declared`; comparable and reasons) in cmake/build_timing.cmake
- [X] T007 [US1] Timing presets `timing-ninja-release` (configure, own folder build/timing-ninja-release; build preset Release, jobs 8) in CMakePresets.json

## Phase 4: User Story 2 - edit loop with stale check (P1)

- [X] T008 [US2] Step `edit` with EDIT_FILE/EDIT_OUTPUT, refusals before any step, microsecond comparison, `stale edit sample` and exit 1 in cmake/build_timing.cmake

## Phase 5: User Story 3 - test-set map and generation samples (P2)

- [X] T009 [US3] Test-set map from `ctest --show-only=json-v1` after ctest-list/ctest steps in cmake/build_timing.cmake
- [X] T010 [US3] Steps generate-sketch|variant|export with <KIND>_COMMAND and <KIND>_OUTPUTS, output hashes, `missing output <path>` in cmake/build_timing.cmake

## Phase 6: Polish

- [X] T011 Update the header comment of cmake/build_timing.cmake (new steps, manifest, "timing samples: after the paid window, in a quiet window")
- [X] T012 Build through the build token; run `^governance\.(r8_build_timing_fixture|r6_perf_runner_cmake)$` and `^(governance|docs)\.` through the test token; record results here

## Dependencies

T001-T002 first (tests), then T003, then US1 (T004-T007), US2 (T008), US3 (T009-T010), then T011-T012. T007 is
parallel with T004-T006 (different file). MVP: US1.

## Phase 7: Convergence

- [X] T013 Align FR-011's wording with the manifest note and header comment ("product timing samples are taken only in a quiet window"; the paid-window date belongs in the notes, not in a permanent file) in specs/1008-mg-1008-build-timing-tooling/spec.md per FR-011 (contradicts)
