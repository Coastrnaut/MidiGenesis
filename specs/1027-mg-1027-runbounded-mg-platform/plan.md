# Implementation Plan: One bounded child-process runner in the platform seam

**Branch**: `round8/mg-1023-1027-errors-helpers` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1027-mg-1027-runbounded-mg-platform/spec.md`

**WIN**: implement after Sat Dec 12 23:59 EST only.

## Summary

- `include/midigenesis/core/platform.h` (namespace mg::platform): `BoundedOptions {double timeoutSeconds = 120;
  std::size_t maxOut = 16 MiB, maxErr = 16 MiB; std::optional<path> cwd; std::optional<std::string> stdinText;
  std::optional<path> stdinFile; std::vector<std::pair<std::string,std::string>> env;}`, `enum class RunKind {Exited,
  Timeout, StartFailed, OutputCap}`, `BoundedResult {RunKind kind; std::optional<int> exitCode; std::string out, err;
  bool truncated; std::string message;}`, `BoundedResult runBounded(const std::string& program, const
  std::vector<std::string>& args, const BoundedOptions& = {})`.
- Windows (src/platform/platform_windows.cpp): CreateProcessW with a quoted UTF-16 command line (existing quoting helper
  of runCommand), pipes for stdout/stderr read on two threads in 64 KiB blocks (keep up to the limit, discard the rest,
  set truncated), stdin from text (written on a thread then closed) or file handle; process assigned to a job object
  with KILL_ON_JOB_CLOSE, created suspended and resumed after assignment; wait with timeout; on timeout
  TerminateJobObject; environment block = inherited + additions.
- POSIX (src/platform/platform_posix.cpp): posix_spawn with `POSIX_SPAWN_SETPGROUP` (own group), poll() on both pipes
  with the deadline, on timeout `kill(-pgid, SIGKILL)` then reap; stdin from text through a pipe or file via
  `posix_spawn_file_actions_addopen`.
- Header-only JSON form `include/midigenesis/core/run_json.h` (mg_core side, because mg_platform does not link the JSON
  parser): `struct BoundedJson {BoundedResult run; Result<Json> json;}` and `runBoundedJson(...)` (parses only when
  kind is Exited).
- Poller (tools/evidence/poll/poll_main.cpp, S9 after MG-1023): the one-shot runs at :94 (bound query), :213 (non-Windows
  exec) and :407 (exec) move to `runBounded` with the poller's timeouts and `maxOut`/`maxErr` = 64 MiB (larger than any
  output the poller records today, so no record changes); timed-out runs record null exit code as now; start failure
  keeps exit 3 and the same stderr line. The watched run at :240 stays on `off::Child`.
- Kept: `platform::runCommand` and `runShellPipe` (signature and behaviour), tests/harness `mgh::run`, checker
  `off::Child`, src/qt/worker.cpp and sandbox.cpp (QProcess, Qt side).
- Tests: test child `tests/core/util/bounded_child.cpp` (own executable `mg_test_bounded_child`, standard library plus
  the OS process call for the grandchild only, no product code); runner test `tests/core/util/bounded_run_check.cpp`
  in mg_core_tests with `core.util_run_bounded_exit`, `_timeout`, `_json`, `_cap`, `_start_failed`, `_args` (spaces,
  quotes, non-ASCII arguments; stdin text and file).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Win32 process/job API; POSIX posix_spawn, poll, killpg

**Storage**: N/A

**Testing**: CTest; evidence poller tests (`evidence.r7_endpoint_poller` self-test and the exec/bound cases under
tests/evidence) as the zero-change regression

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: platform seam

**Performance Goals**: none measured

**Constraints**: no new source file in src/ (S6 untouched: code goes into the existing platform_windows.cpp and
platform_posix.cpp); poller records unchanged; WIN window respected

**Scale/Scope**: 1 seam function (2 implementations), 1 header-only JSON form, 3 poller call sites, 2 test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains / platform seam: OS code only in the platform files. PASS
- II Offline/deterministic: no network; outputs unchanged. PASS
- III Qt-free core: no Qt. PASS
- V Test-first: child modes before poller move. PASS
- VI Honest quality: no timing or memory claims; tree kill is a documented intended difference. PASS
- Scope: RC1 sources untouched until the window closes (WIN); S9 order kept. PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1027-mg-1027-runbounded-mg-platform/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/run-bounded.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/platform.h        runBounded, BoundedOptions, BoundedResult, RunKind
src/platform/platform_windows.cpp           Windows implementation
src/platform/platform_posix.cpp             POSIX implementation
include/midigenesis/core/run_json.h         NEW header-only JSON form
tools/evidence/poll/poll_main.cpp           3 one-shot call sites (after the window)
tests/core/util/bounded_child.cpp           NEW test child
tests/core/util/bounded_run_check.cpp       NEW
tests/core/CMakeLists.txt                   append (child executable + tests)
```

**Structure Decision**: implementation inside the existing seam files; JSON form on the core side.

## Complexity Tracking

No constitution violations.
