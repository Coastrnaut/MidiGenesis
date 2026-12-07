# Implementation Plan: tools/repo_check and the CMake scripts on the platform seam

**Branch**: `feat/mg-986-988-linux-seams` (group L2) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

1. Checks: performance_gate.cpp (`textNewlines` -> `mg::platform::toTextNewlines`), perf_report.h (folder-open error
   name by `kWindows`), release_readiness.cpp and screenshot_inventory.cpp and ux_json.cpp and offline_probe.cpp
   (case-insensitive names by `kCaseInsensitiveFileNames`). mg_repo_check already links mg_core, which links
   mg_platform PUBLIC.
2. Offline probe layer: `checks/offline_probe_os.cpp` -> `checks/offline_probe_os_windows.cpp` (body unchanged, outer
   `#if` removed) and new `checks/offline_probe_os_posix.cpp` (/proc implementation). tools/repo_check/CMakeLists.txt
   filters both out of the glob and adds the host's one. tooling_portable allowlist renamed.
3. Scripts: new `cmake/host_platform.cmake` (MG_HOST_WINDOWS, MG_HOST_EXE, MG_HOST_PRESET_FAMILY, test input
   MG_SIMULATE_HOST). msvc_env.cmake: off Windows run the command directly. agent_slot.cmake: default CONFIGURE_PRESET
   and mg_ledger candidates by host. gate.cmake: presets `${family}`, `${family}-debug|-release|-core|-core-debug|
   -core-release|-install`, job runner and `.exe` names by host. build_token.cmake after C23 only.
4. Tests: `governance.r7_repo_check_portable` (cmake -P scan with planted self-test) and
   `governance.r7_cmake_scripts_portable` (simulated POSIX host + real-host Windows equality).

## Technical Context

**Language/Version**: C++20; CMake >= 3.25 script mode
**Primary Dependencies**: mg_platform (via mg_core); POSIX/Linux: `/proc`, `fork`/`execvp`/`pipe`/`waitpid`, BSD sockets
**Storage**: N/A
**Testing**: existing governance/repo_check CTests unchanged; 2 new CTests
**Target Platform**: Windows x64 (record); Linux x64 (compile and self-test left to the first Linux build)
**Project Type**: repository tooling
**Performance Goals**: unchanged
**Constraints**: Windows verdicts, logs and manifests byte-identical; tooling-portable rules (no Windows header outside
the allowlisted layer; CMake scripts without shell commands except msvc_env's allowlisted vcvars call)
**Scale/Scope**: 6 check files, 1 OS layer split + ~350 lines POSIX, 4 scripts + 1 include, 2 test drivers

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows primary, Linux by seam, no MinGW | pass |
| II Offline (probe gains a Linux observer; no network use) | pass |
| V Evidence (unchanged existing tests + simulated-host tests) | pass |
| VI Honest claims (Linux runs reported not run) | pass |

## Project Structure

```text
tools/repo_check/checks/{performance_gate,release_readiness,screenshot_inventory,ux_json,offline_probe}.cpp, perf_report.h
tools/repo_check/checks/offline_probe_os_windows.cpp   (renamed from offline_probe_os.cpp)
tools/repo_check/checks/offline_probe_os_posix.cpp     (new)
tools/repo_check/CMakeLists.txt, tools/repo_check/checks/tooling_portable.cpp
cmake/host_platform.cmake (new), cmake/msvc_env.cmake, cmake/agent_slot.cmake, cmake/gate.cmake, cmake/build_token.cmake (after C23)
tests/governance/r7/repo_check_portable_test.cmake, tests/governance/r7/cmake_scripts_portable_test.cmake, tests/governance/CMakeLists.txt
```

## Complexity Tracking

None.
