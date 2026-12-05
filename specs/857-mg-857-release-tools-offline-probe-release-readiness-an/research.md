# Research: MG-857 release tools in C++ and CMake

## R1 Observing connections without the Python ctypes calls
- Decision: one platform file with the same Windows calls the Python tool made through ctypes (connection tables with
  owner pid, process snapshot, process creation times); a stub reporting "observer unavailable" elsewhere.
- Rationale: standard C++ has no access to connection tables; the probe is a security proof of the constitution and must
  keep its 5 ms sampling and process-tree attribution.
- Alternatives: polling `netstat -ano` through popen (shell dependent, ~100+ ms per sample, no reliable child pid
  through popen); dropping the observer (removes the proof). Rejected.

## R2 Starting watched programs
- Decision: the platform layer starts programs (needs the pid for the observer, pipes for the output tails, a timeout
  kill). popen (the mg_ledger precedent) gives no pid.
- Alternatives: CMake execute_process driving the child (no concurrent observer). Rejected.

## R3 Readiness tags without git
- Decision: read loose tag refs and packed-refs from the repository files (worktree `gitdir:` and `commondir` honoured).
- Rationale: mg_repo_check starts no process for checks; the result equals `git for-each-ref refs/tags` for the live
  tree and the planted trees.

## R4 Harness folding
- Decision: readiness cases as C++ planted cases (`--self-test`, the MG-851/MG-852 pattern); probe pure cases as C++
  planted cases and its process cases in a `cmake -P` driver (exit codes and JSON fields checked with `string(JSON)`).

## R5 Per-step TEMP/TMP in CMake
- Decision: `execute_process(ENVIRONMENT TEMP=... TMP=...)` (CMake 4.4, verified on the host's 4.4.0), falling back to
  `set(ENV{...})` around the call on older CMake.

## R6 Package extraction
- Decision: `file(ARCHIVE_EXTRACT ... LIST_ONLY)` for the unsafe-path check, then `file(ARCHIVE_EXTRACT)`; same failure
  messages as the Python smoke.
