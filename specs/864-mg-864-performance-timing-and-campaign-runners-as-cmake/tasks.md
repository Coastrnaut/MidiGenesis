# Tasks: Performance, timing and campaign runners as CMake scripts (MG-864, R6-288)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/runners.md, quickstart.md
**Tests**: required (preamble S5, test-first). Named tests: `governance.r6_perf_runner_cmake`,
`governance.r6_repo_check_batch_parity`.

## Phase 1: Setup

- [X] T001 Record the base CTest name list (`ctest --preset windows-msvc-release -N`) to .autonomy/evidence/MG-864/ctest-names-before.txt
- [X] T002 [P] Create the fixture project tests/repo_check/r6-288/timing-project/ (CMakeLists.txt with LANGUAGES NONE, a custom target depending on three touch files, one test; CMakePresets.json with presets windows-msvc and windows-msvc-core; touch files src/test.txt, src/core.txt, include/ast.txt)
- [X] T003 [P] Write the recorded field lists tests/repo_check/r6-288/expected-fields.json (timing, timing_step, campaign, campaign_report, exactly as data-model.md)

## Phase 2: Foundational

- [X] T004 Write the stand-in tests/repo_check/drivers/perf_standin.cpp (standard C++20: `--list` prints MG_PERF_STANDIN_LIST entries one per line; otherwise appends argv and QT_QPA_PLATFORM to MG_PERF_STANDIN_MARKER, copies MG_PERF_STANDIN_REPORTS/<basename of --out> to --out, MG_PERF_STANDIN_MODE `sleep` sleeps 60 s after writing, `exit:N` returns N)
- [X] T005 Register mg_perf_standin and governance.r6_perf_runner_cmake (pass `perf runners cmake: OK`, TIMEOUT 600, registrations entry `performance-gate`) in tests/repo_check/batches/r6-288.cmake
- [X] T006 Write the driver skeleton tests/repo_check/drivers/r6-288-perf-runners.cmake (expect/run/check helpers, summary line, scratch folder)
- [X] T007 Write the batch helpers cmake/perf_runner_common.cmake (exit code, JSON quoting, microsecond timestamps, seconds formatting, path normalisation, Qt bin folder, exe suffix, git revision)

## Phase 3: User Story 1 - Performance gate run from CMake (P1)

Independent test: driver gate cases against the stand-in build.

- [X] T008 [US1] Add driver cases gate.full, gate.runner_resolution, gate.quick_only, gate.timeout, gate.missing_executable, gate.existing_folder, gate.bad_manifest to tests/repo_check/drivers/r6-288-perf-runners.cmake (fail before T009)
- [X] T009 [US1] Implement cmake/perf_gate.cmake per plan §perf_gate.cmake (manifest via string(JSON), run folder refusal, revision label, ONLY, program resolution with `<runner> --list`, execute_process TIMEOUT, `.partial`, commands.txt, performance-gate run/check, exit 2/run exit)

## Phase 4: User Story 2 - Build timing from CMake (P1)

Independent test: driver timing cases on the fixture project copy.

- [X] T010 [US2] Add driver cases timing.full, timing.own_tree, timing.not_fresh, timing.unknown_step, timing.bad_preset, timing.missing_touch, timing.configure_fails (fail before T011)
- [X] T011 [US2] Implement cmake/build_timing.cmake per plan §build_timing.cmake (refusals exit 2, steps, logs, report fields of data-model.md, exit 1 on a failed step)

## Phase 5: User Story 3 - Campaign run from CMake (P2)

Independent test: driver campaign cases with the real midigenesis CLI.

- [X] T012 [US3] Add driver cases campaign.start, campaign.resume, campaign.no_config, campaign.no_exe, campaign.timeout (fail before T013)
- [X] T013 [US3] Implement cmake/campaign.cmake per plan §campaign.cmake (refusals exit 2, logs, summary fields of data-model.md, timeout exit 1 with exitCode null)

## Phase 6: User Story 4 - Guides, deletion and parity (P1)

Independent test: driver guide cases, governance.r6_repo_check_batch_parity, docs.check.

- [X] T014 [US4] Add driver cases guides.commands, guides.no_deleted_scripts and portable.no_shell (FR-006: no cmd, powershell, windows.h or ComSpec in cmake/perf_runner_common.cmake, cmake/perf_gate.cmake, cmake/build_timing.cmake, cmake/campaign.cmake, tests/repo_check/drivers/perf_standin.cpp) (fail before T016)
- [X] T015 [US4] Run the parity cases (old PowerShell beside the new CMake runner: current-tree, missing-executable, timing-fixture, campaign-fixture; plus the real-build gate run ONLY=studio QUICK=ON) and write .autonomy/evidence/MG-864/parity.md with exit codes, defect lines and digests
- [X] T016 [US4] In one commit: update docs/guides/build.md, docs/guides/campaigns.md, docs/lab/engineering/rounds/round3/research/performance-gate.md and the comment in tests/performance.cmake; add tests/repo_check/parity/r6-288.json; delete scripts/run-performance-gate.ps1, scripts/build_timing.ps1, scripts/run-campaign.ps1
- [X] T017 [US4] Record the CTest name list after the switch to .autonomy/evidence/MG-864/ctest-names-after.txt and the diff (only +governance.r6_perf_runner_cmake) in parity.md

## Phase 7: Polish

- [X] T018 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_perf_runner_cmake|governance\.r6_repo_check_batch_parity)"` gives Total Tests: 2
- [X] T019 Run the named tests plus docs.check in windows-msvc-release (below normal, -j 8) and save the log under .autonomy/evidence/MG-864/
- [X] T020 Core-release build and tests: skipped (B6, gate covers); note it in the evidence summary
- [X] T021 Merge main, Release build, full Release ctest (-j 8, below normal); write .autonomy/evidence/MG-864/summary.md (commands, exit codes, log sha256, revision); no home paths
- [X] T022 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), slot clean, P9 report

## Dependencies

Phase 1 → Phase 2 → US1, US2, US3 (independent of each other, all edit the shared driver file, so sequential) → US4
(needs all three runners for parity and deletion) → Polish.

## Parallel examples

T002 and T003 touch disjoint files. The runner implementations (T009, T011, T013) are disjoint files but share the
driver, so they run one after the other in this slot.

## Implementation strategy

MVP = US1 (gate runner accepted by the R6-276 check). Then US2, US3, and US4 (deletion only after every runner passes
its cases and parity is recorded).
