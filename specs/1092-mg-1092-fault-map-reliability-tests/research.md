# Research: Fault map and reliability tests (MG-1092)

## R1 Where the existing fault coverage lives
- Decision: the map names existing tests instead of re-testing: Round 3 crash children (`test_crash_before_dispatch`,
  `test_crash_after_dispatch`, `test_crash_after_candidate`, `test_crash_during_approval`,
  `test_crash_during_manual_edit`, MG-558..562), storage faults (`core.fault_autosave_uncertain_standalone`,
  `test_fault_disk_access`, `test_fault_corruption`, MG-563..564), the real-file race `test_fault_edit_race` (MG-565), `test_fault_archive_portability` (MG-566),
  `test_fault_consent_race` (MG-567), the atomic writer
  (`core.util_save_atomic_faults|kill|race`, MG-1025) and MGL robustness `test_mgl_robustness` (MG-166). Names checked with `ctest -N` on 2026-12-10.
- Rationale: the reviewer needs one map; duplicating those Qt/SQLite tests would add run time and no coverage.
- Alternatives: a new SQLite crash test here (rejected: Qt-bound, already covered by MG-558..562).

## R2 Crash child writer path
- Decision: loop rounds use `mg::saveProject` (product path, through the shared atomic writer); the paused round uses
  `platform::saveAtomic` with `pauseBeforeReplace` and the same `projectText` bytes.
- Rationale: the only way to hold the product writer before the replace is the documented test switch.

## R3 Kill mechanism
- Decision: `mgh::Session::wait(short)` (job object on Windows, process group on POSIX) kills the child tree.
- Rationale: kills only the test's own children; the harness already retries 0xC0000142 start failures.

## R4 Grandchild-gone evidence
- Decision: a `platform::NamedProcessLock` held by the grandchild; the lock frees only when that process ends.
- Rationale: portable (named mutex / flock) and needs no PID lookup, which can be reused.
- Alternatives: `otherProcessExeNames()` (rejected: names only, other tests run the same launcher).

## R5 Registered-test list
- Decision: `ctest -N` in the build tree, run through `platform::runCommand`; lines `Test #<n>: <name>`.
- Rationale: matches the clarification (platform-filtered tests count as not registered there).

## R6 Concurrency store
- Decision: `MemoryWorkspaceStore` (thread-safe, one writer at a time) with two `WorkspaceService::open` instances,
  and `WriterQueue` over a factory returning the same store.
- Rationale: Qt-free; the real-file race is MG-565's.

## R7 Malformed corpus generation
- Decision: in-test derivation from small valid samples (all truncations, 256 seeded single-bit flips) plus hand
  cases; no corpus files checked in.
- Rationale: deterministic, small, reviewable; seed printed.
