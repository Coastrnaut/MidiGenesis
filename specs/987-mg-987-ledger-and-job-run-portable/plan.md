# Implementation Plan: tools/ledger and tools/job_run on the platform seam

**Branch**: `feat/mg-986-988-linux-seams` (group L2) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

mg_ledger_lib links `mg_platform` (MG-986) and replaces every `_WIN32` branch: process.cpp builds the command with
`mg::platform::quoteArgument` and runs it with `mg::platform::runShellPipe` (temp-file handling for stdin/stderr stays
in process.cpp, unchanged names `mg_ledger_<seed>_<n>_<tag>.tmp`); reports.cpp, text.cpp, validate.cpp and bind.cpp
use `mg::platform::kWindows`, `toTextNewlines`/`kTextNewline` and `kCaseInsensitiveFileNames`. The tooling-portable
allowlist entry for tools/ledger/process.cpp (shell-launch) is removed because the file no longer calls a pipe
function. New CTest `ledger_cpp.r7_portable` (cmake -P driver `tests/ledger_cpp/r7_portable.cmake`) scans the moved
tools and self-tests with a planted defect. After chore C23 lands: tools/job_run moves its job-object code behind a
seam primitive (`runInProcessTree`, Windows job object / POSIX exec) and joins the scan list.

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
**Scale/Scope**: 5 ledger sources, 1 CMake line, 1 allowlist entry, 1 test driver; job_run after C23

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
tools/repo_check/checks/tooling_portable.cpp      # allowlist entry removed
tests/ledger_cpp/r7_portable.cmake, tests/ledger_cpp/CMakeLists.txt
tools/job_run/main.cpp, tools/job_run/CMakeLists.txt, include/midigenesis/core/platform.h, src/platform/*  # after C23
```

## Complexity Tracking

None.
