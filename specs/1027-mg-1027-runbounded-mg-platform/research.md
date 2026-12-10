# Research: MG-1027

## R1. Which existing runner to follow
- **Decision**: follow tests/harness/subprocess.cpp (`mgh::run`: job object, reader threads, process group) and
  src/platform/tree_runner_*.cpp (owned tree) for design, written fresh in the seam (mgh stays independent by rule).
- **Alternatives**: move mgh::run into product (breaks test independence); extend runCommand (temp-file based, no
  streaming, signature used by callers).

## R2. Output cap behaviour
- **Decision**: drain and discard after the limit (spec FR-003); the child is not stopped for exceeding output.
- **Rationale**: stopping would change exit codes and partial writes of callers; draining keeps the child unblocked.

## R3. Job object timing (Windows)
- **Decision**: CREATE_SUSPENDED, AssignProcessToJobObject, ResumeThread, so no grandchild escapes the job before
  assignment. KILL_ON_JOB_CLOSE makes a crash of the caller also stop the tree.

## R4. JSON form location
- **Decision**: header-only on the core side (run_json.h): mg_platform does not link mg_core (src/CMakeLists.txt:38).
- **Codes**: parser's own `json.*` codes (src/core/json.cpp: json.syntax, json.truncated, json.trailing, ...); no new
  registry entry.

## R5. Poller limits
- **Decision**: 64 MiB per stream for the poller's moved calls; the PowerShell bound query output is a few KB and the
  exec stdout is written to a file today without a limit. A larger-than-64 MiB exec output would now be truncated:
  accepted and documented (no RC1 run of record writes more than a few MB; checked at implement time against the
  committed RC1 run sizes, read-only).

## R6. Start failures
- **Decision**: `start_failed` with the OS error text; Windows 0xC0000142 with no output is reported as
  `start_failed` too (message names the code). No retry inside runBounded (spec edge case); the poller keeps its
  existing retry loop where it has one (bound query attempts).

## R7. Test child
- **Decision**: separate executable with modes `exit3`, `tree_sleep <pidfile>` (starts itself in `sleep` mode,
  writes the grandchild pid), `badjson`, `flood_err <MiB>`, `echo_args`, `cat_stdin`. The test checks grandchild
  absence by pid after the timeout (OpenProcess/GetExitCodeProcess on Windows, kill(pid,0) on POSIX).
