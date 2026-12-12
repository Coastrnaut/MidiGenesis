# Tasks: One bounded child-process runner in the platform seam (MG-1027)

**Input**: Design documents from `specs/1027-mg-1027-runbounded-mg-platform/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/run-bounded.md, quickstart.md

**Tests**: requested (SC-001..SC-005, FR-009); child modes and runner tests first, poller move last.

**Start rule (WIN)**: no task starts before Sat Dec 12 23:59 EST and the lead's go; MG-1006 done and MG-1023
implemented on the branch; tools/evidence edits follow S9 (after MG-1023). Builds/tests only through the token
wrappers (`-DMODE=try`, -j 8, below-normal, ctest -j 4 --timeout 900).

## Phase 1: Setup

- [x] T001 Merge current base, record the SHA; confirm the WIN window has closed and note the time (EST) in the implement commit
- [x] T002 Create the test child `tests/core/util/bounded_child.cpp` (standard library plus the OS call to start itself for the grandchild; no product headers) with modes `exit3` (print "x", exit 3), `tree_sleep <pidfile>` (start itself as `sleep 120`, write the grandchild pid, sleep 120 s), `sleep <s>`, `badjson` (print `{"a":`, exit 0), `flood_err <MiB>` (write that many MiB of 'e' to stderr, exit 0), `echo_args` (print each argument on its own line), `cat_stdin` (copy stdin to stdout)
- [x] T003 Append to `tests/core/CMakeLists.txt`: executable `mg_test_bounded_child` from T002; `mg_test_program(mg_core_tests util_bounded_run_check util/bounded_run_check.cpp)`; tests `core.util_run_bounded_exit`, `_timeout`, `_json`, `_cap`, `_start_failed`, `_args` passing `$<TARGET_FILE:mg_test_bounded_child>`

## Phase 2: Foundational

- [x] T004 Declare in `include/midigenesis/core/platform.h`: `RunKind {Exited, Timeout, StartFailed, OutputCap}`, `runKindName`, `BoundedOptions` (timeoutSeconds = 120, maxOut = 16 MiB, maxErr = 16 MiB, cwd, stdinText, stdinFile, env), `BoundedResult` (kind, optional exitCode, out, err, truncated, message), `runBounded(program, args, options = {})`; "at most one stdin form; both set -> StartFailed before starting"

## Phase 3: User Story 1 - Bounded runner (P1)

**Independent test**: the six `core.util_run_bounded_*` tests.

- [x] T005 [US1] Write `tests/core/util/bounded_run_check.cpp` cases: exit (exited, 3, "x", not truncated); timeout (2 s limit on `tree_sleep`, kind timeout, no exit code, child and grandchild pids gone: Windows OpenProcess + GetExitCodeProcess != STILL_ACTIVE, POSIX kill(pid,0) fails); json (`runBoundedJson` on `badjson`: run exited 0, json fails with `json.truncated`); cap (`flood_err 64`, maxErr 1 MiB: output_cap, err.size() == 1048576, truncated, exit code 0 reported); start_failed (missing program: message names it, no exception; both stdin forms -> start_failed); args (spaces, quotes, non-ASCII arguments round-trip through `echo_args`; stdin text and stdin file through `cat_stdin`; env addition visible to the child)
- [x] T006 [P] [US1] Implement Windows `runBounded` in `src/platform/platform_windows.cpp`: job object with KILL_ON_JOB_CLOSE, CREATE_SUSPENDED then assign then resume, quoted UTF-16 command line (reuse runCommand's quoting), environment block = inherited + additions, two reader threads in 64 KiB blocks keeping up to the limit and discarding the rest, stdin from text (writer thread then close) or file handle, wait with the timeout, TerminateJobObject on timeout, outcome precedence Timeout > OutputCap > Exited, never throw
- [x] T007 [P] [US1] Implement POSIX `runBounded` in `src/platform/platform_posix.cpp`: posix_spawn with POSIX_SPAWN_SETPGROUP, environment = inherited + additions, poll() on both pipes until the deadline, `kill(-pgid, SIGKILL)` and reap on timeout, stdin via pipe (text) or `posix_spawn_file_actions_addopen` (file), same precedence, never throw
- [x] T008 [US1] Create header-only `include/midigenesis/core/run_json.h`: `BoundedJson {platform::BoundedResult run; Result<Json> json;}`, `runBoundedJson` parsing stdout with `Json::parse` only when kind is Exited (otherwise json fails with `proc.timeout`, `proc.output_cap` or `proc.start` from the MG-1023 registry, per spec FR-005)

## Phase 4: User Story 2 - Poller one-shot runs (P2)

**Independent test**: `evidence.r7_endpoint_poller` and the evidence exec/bound tests unchanged.

- [x] T009 [US2] Record the poller tests' outputs before the change (`ctest -R "^evidence\." -j 4 --timeout 900`, save the list of results)
- [x] T010 [US2] Move `tools/evidence/poll/poll_main.cpp` :94 (bound query), :213 (non-Windows exec) and :407 (exec) to `runBounded` with their current timeouts, maxOut = maxErr = 64 MiB, env/cwd/stdin file from `launch`; keep the records (timeout -> null exit code, start failure -> exit 3 and the same stderr line, stdout/stderr files written as today); leave :240 on `off::Child`
- [x] T011 [US2] Rerun the poller tests and compare with T009

## Phase 5: Polish

- [x] T012 Build Release through the build token; targeted tests through the test token: `^core\.util_run_bounded_`, `^evidence\.`, `^(governance|docs)\.` (only the four known failures)
- [x] T013 Confirm `tests/harness/subprocess.*`, `tools/repo_check/checks/offline_probe_os*`, `platform::runCommand`/`runShellPipe` and `src/CMakeLists.txt` unchanged (SC-005, FR-008)

## Dependencies & Execution Order

- T001-T004 first; T005 before T006/T007; T008 after T006/T007; US2 after US1 and after the window.

## Parallel Opportunities

- T006 and T007 (different platform files).

## Implementation Strategy

MVP = US1 (AC04). Then US2. WIP commit per phase.

## Notes

- T001: branch round8/mg-1022-1027 from origin/round8/integ-next 23aa63791. The WIN wait is replaced by the lead's go of
  2026-12-10: branch-only work, the RC1 bin-root and run folders are untouched (spec Clarifications session 2026-12-10).
- T002/T005 deviations (spec Clarifications session 2026-12-10): the tree test uses heartbeat files instead of pid files
  (`tree_sleep <beat>` starts the grandchild `beat <beat>.grand` and beats to `<beat>.child`); the case passes when both
  files grew before the stop and neither grows over 1.5 s after it, the same check on Windows, Linux and macOS without
  pid probing. The limit is 5 s (not 2 s) so the grandchild has started under load. Extra modes: `beat`, `print_env`,
  `pwd` for the env and cwd cases.
- T006/T007: leftovers are stopped after a normal exit too (job / process group); a Windows loader failure
  (0xC0000142 / 0xC000012D with no output) is StartFailed with the exit code kept; POSIX reports a signal end as the
  negated signal number. POSIX code is not compiled locally (no Linux toolchain in this slot); the Linux and macOS CI
  jobs compile it.
- T009/T011: `^evidence\.` before the poller move (build d6cc2c2bc) and after it (5678cf59a): the same 134 tests with
  the same per-test results (130 passed, 4 r8_kit_ctl skipped), evidence.r7_endpoint_poller passed both times; the
  merged build (278dc58fa) passes it again.
- T012: core.util_run_bounded_{exit,timeout,json,cap,start_failed,args} 6/6 passed on 278dc58fa; governance/docs as in
  MG-1022 T014 (only the known EBR-007).
- T013: `git diff 23aa63791` shows no change to tests/harness, tools/repo_check/checks/offline_probe_os*,
  src/CMakeLists.txt or platform::runCommand/runShellPipe.
