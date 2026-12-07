# Implementation Plan: tools/ledger and tools/job_run on the platform seam

**Branch**: `feat/mg-986-988-linux-seams` (group L2) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

mg_ledger_lib links `mg_platform` (MG-986) and replaces every `_WIN32` branch: process.cpp runs git and the Spec Kit
scripts through `mg::platform::runCommand` (which quotes with `quoteArgument`, runs `runShellPipe` and passes stdin
and stderr through its own temp files; git's stderr is discarded as before); reports.cpp, text.cpp, validate.cpp and bind.cpp
use `mg::platform::kWindows`, `toTextNewlines`/`kTextNewline` and `kCaseInsensitiveFileNames`. The tooling-portable
allowlist entry for tools/ledger/process.cpp (shell-launch) is removed because the file no longer calls a pipe
function. New CTest `ledger_cpp.r7_portable` (cmake -P driver `tests/ledger_cpp/r7_portable.cmake`) scans the moved
tools and self-tests with a planted defect. After chore C23 landed (ab0be97f3, merged into the branch): the job-object
code of tools/job_run/main.cpp, with C23's console-host and sccache changes, moves unchanged into the seam primitive
`mg::platform::runOwnedTree(argc, argv)` (src/platform/tree_runner_windows.cpp; POSIX exec in tree_runner_posix.cpp;
CMake picks one into mg_platform); mg_job_run's main only calls it and links mg_platform; its tooling-portable entry
is removed and tools/job_run joins the r7_portable scan list.

## Technical Context

**Language/Version**: C++20, CMake >= 3.25
**Primary Dependencies**: mg_platform only (mg_ledger_lib still links no mg_core and no Qt)
**Storage**: N/A
**Testing**: existing ledger_cpp case sets (expected-output diffs), new `ledger_cpp.r7_portable`, old/new validate comparison
**Target Platform**: Windows x64 (record), Linux x64 (build only, dev fixtures)
**Project Type**: command-line tools
**Performance Goals**: unchanged
**Constraints**: byte-identical Windows output; `/W4 /WX`; the include folder of mg_ledger_lib holds a process.h that
shadows the CRT `<process.h>` (seam headers included as `midigenesis/core/platform.h`, no new short header names)
**Scale/Scope**: 5 ledger sources, 1 CMake line, 2 allowlist entries, 1 test driver; job_run (2 seam files, main.cpp,
CMakeLists.txt) after C23

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain (Linux as seam, no MinGW) | pass |
| II Offline, deterministic | pass (no new I/O; output byte-identical) |
| III Modular, Qt-free | pass (mg_platform only) |
| V Evidence | pass (case sets + old/new validate diff + planted self-test) |
| VI Honest claims | pass (Linux build not run is reported as such) |

## Project Structure

```text
tools/ledger/{process,reports,text,validate,bind}.cpp, tools/ledger/process.h, tools/ledger/CMakeLists.txt
tools/repo_check/checks/tooling_portable.cpp      # process.cpp and job_run/main.cpp entries removed
tests/ledger_cpp/r7_portable.cmake, tests/ledger_cpp/CMakeLists.txt
tools/job_run/main.cpp, tools/job_run/CMakeLists.txt, include/midigenesis/core/platform.h (runOwnedTree),
src/platform/tree_runner_windows.cpp, src/platform/tree_runner_posix.cpp, src/CMakeLists.txt     # after C23
```

## Complexity Tracking

None.
