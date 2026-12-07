# Tasks: tools/repo_check and the CMake scripts on the platform seam (MG-988)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/scripts-and-scan.md, quickstart.md
**Tests**: requested (FR-006): `governance.r7_repo_check_portable`, `governance.r7_cmake_scripts_portable`.

## Phase 1: Setup

- [X] T001 List the existing CTests of the moved checks and scripts (tests/governance, tests/repo_check) as the unchanged-Windows set for T009 and T016

## Phase 3: User Story 1 - checks on the seam traits (P1)

- [X] T002 [P] [US1] tools/repo_check/checks/performance_gate.cpp: `textNewlines` -> `mg::platform::toTextNewlines`
- [X] T003 [P] [US1] tools/repo_check/checks/perf_report.h: folder-open error name by `mg::platform::kWindows`
- [X] T004 [P] [US1] tools/repo_check/checks/release_readiness.cpp, screenshot_inventory.cpp, ux_json.cpp, offline_probe.cpp: lower-casing and ordering by `mg::platform::kCaseInsensitiveFileNames` (`if constexpr`)
- [X] T005 [US1] Write tests/governance/r7/repo_check_portable_test.cmake per the contract and register `governance.r7_repo_check_portable` in tests/governance/CMakeLists.txt

## Phase 4: User Story 2 - offline probe on Linux (P1)

- [X] T006 [US2] `git mv` tools/repo_check/checks/offline_probe_os.cpp to offline_probe_os_windows.cpp, drop the `#if defined(_WIN32)` wrapper and the stub branch (body otherwise unchanged)
- [X] T007 [US2] Write tools/repo_check/checks/offline_probe_os_posix.cpp (/proc/net rows with owner pid by fd inode, descendants from the parent field of /proc/<pid>/stat (Linux reparents orphans, so no start-time guard is needed), fork/exec child with pipes, environment, working directory, timeouts and kill, loopback proxy sink, seeded self-test child, connectOnce, currentEnvironment, selfPath, pathSeparator ':'); unreadable /proc -> `Unavailable`
- [X] T008 [US2] tools/repo_check/CMakeLists.txt: exclude both layers from the glob, add the host's one; tools/repo_check/checks/tooling_portable.cpp allowlist entry renamed to offline_probe_os_windows.cpp (reason text updated) and a permanent shell-launch entry added for offline_probe_os_posix.cpp (fork/execve)
- [X] T009 [US2] Re-configure, build, run the offline-probe, tooling-portable and moved-check CTests plus `governance.r7_repo_check_portable`

## Phase 5: User Story 3 - scripts on the host rule (P2)

- [X] T010 [US3] Write cmake/host_platform.cmake (MG_HOST_WINDOWS, MG_HOST_EXE, MG_HOST_PRESET_FAMILY; `MG_SIMULATE_HOST` = windows|posix, else FATAL_ERROR)
- [X] T011 [P] [US3] cmake/msvc_env.cmake: include the host rule; off Windows run the command directly and exit with its code
- [X] T012 [P] [US3] cmake/agent_slot.cmake: default CONFIGURE_PRESET = MG_HOST_PRESET_FAMILY; mg_ledger candidates with MG_HOST_EXE; new `ACTION=host` prints `preset=<family>` and `exe=<suffix>`
- [X] T013 [P] [US3] cmake/gate.cmake: step presets from `GATE_PRESET_FAMILY` (default MG_HOST_PRESET_FAMILY), job runner and mg_ledger names by host; Windows text unchanged
- [X] T014 [US3] Write tests/governance/r7/cmake_scripts_portable_test.cmake per the contract and register `governance.r7_cmake_scripts_portable`
- [X] T015 [US3] cmake/build_token.cmake on the host rule ONLY after chore C23 is on main and merged (check `git log main --oneline | grep -i C23`); otherwise leave open and report
- [X] T016 [US3] Run `governance.build_token`, `governance.job_run`, `governance.r6_agent_slot_*`, `governance.r6_gate_*`, `governance.msvc_flags_guard` and the new test

## Phase 6: Polish

- [X] T017 Linux: compile mg_repo_check and run the offline-probe self-test and script tests when a toolchain exists; otherwise record "not run: no GCC/CMake in WSL"
- [X] T018 Commit; report SC-001..SC-005

## Dependencies

T002..T004 parallel -> T005. T006 -> T007 -> T008 -> T009. T010 -> T011..T013 parallel -> T014 -> T016. T015 gated on C23. MVP: US1 + US2.

## Phase 7: Convergence

- [X] T019 State the reason when cmake/gate.cmake skips the job runner off Windows and refuse the win64 `zip-check` step off Windows with a stated reason per US3 (partial)
