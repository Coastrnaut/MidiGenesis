# Research: MG-1151 NE6' b

All Technical Context items were resolved from the spec, its Clarifications, design v6.9 (§11, §12 m14, §13 "Journal
lock on process death"), RP-202 fixture review rows 3 and 7, F0 receipt row 7 and the existing platform seam. No
NEEDS CLARIFICATION remains.

## R1. How the driver learns a child's PID before the child does any work

- **Decision**: an optional `onStarted(pid, startTime)` callback in MG-1027's `BoundedOptions`, called while the child
  cannot run yet (Windows: the process is already created suspended and assigned to its job by MG-1027, the callback runs
  before `ResumeThread`; POSIX: the spawned child first blocks reading a start pipe, the parent closes it after the
  callback). The driver's callback appends and flushes the PID file line and the cell-log line.
- **Rationale**: FR-001 says "before the child does any work"; MG-1027 already creates suspended on Windows, so this is
  a small extension; callers that do not set the callback are unchanged (MG-1027 tests unchanged, SC-005).
- **Alternatives considered**: reading the PID after start (a race with child work, fails FR-001); a second launcher
  beside `runBounded` (two launch paths, rejected by MG-1027's one-runner rule).

## R2. Identifying "our" process safely (PID reuse)

- **Decision**: record PID plus process start time; `stopRecordedProcess(pid, startTime)` opens the process, reads its
  start time and stops it only on an exact match; otherwise returns `pid_reused` (logged "PID reused") or `not_alive`.
  Start time sources: Windows `GetProcessTimes` creation FILETIME (100 ns units); Linux `/proc/<pid>/stat` field 22
  (clock ticks since boot); macOS `proc_pidinfo(PROC_PIDTBSDINFO)` `pbi_start_tvsec`/`pbi_start_tvusec`. The value is an
  opaque integer string compared for equality only on the same machine.
- **Rationale**: the 2026-12-07 cross-slot kill lesson (CLAUDE.md: own recorded PIDs only, never command-line
  matching); PID numbers are reused, start times make the pair unique.
- **Alternatives considered**: matching by executable name or command line (forbidden by FR-002); relying only on job
  objects (Windows only, and a crashed driver loses its job handle).
- **Residual race**: a POSIX check-then-kill leaves a tiny window in which the PID could be reused; accepted because
  children of a live driver are its own (not reaped, so the PID cannot be reused while the zombie exists) and after a
  driver crash the children are re-parented; documented in the contract. On Linux `pidfd_open` may be used when
  available to close the window (same outcome codes).

## R3. Journal lock on process death

- **Decision**: a lock file `journal.lock` beside the MG-1079 journal holding `{"pid", "start_time"}`, taken with
  create-exclusive. A restarted driver that finds it checks the holder with `processStartTime`; only if the holder is
  not alive (or the start time differs) does it log `lock_holder_dead pid=<p> start=<t>`, replace the lock file, call
  the MG-1079 replay from the last flushed entry, and only then continue. A live holder: refuse with
  `ne6.lock_held` and exit, no send. Replay failure: `ne6.halt.journal_replay` (study-level halt, §11 row "Journal
  unreadable or inconsistent on replay"), no send.
- **Rationale**: design v6.9 §13 allows either an OS lock or a lock file treated as stale after a logged PID check; the
  lock file gives a visible, testable log line (FR-004, US2 AS2). If MG-1079's journal API already provides an OS lock,
  the lock file is still written so the holder identity is logged; the OS lock remains the mutual-exclusion authority.
- **Alternatives considered**: `NamedProcessLock` alone (ends with the process but leaves no recorded holder to log).

## R4. What resume does with a held request

- **Decision**: per Clarification 1, a cell with a dispatched, unsettled request after replay closes as
  `stopped: held request` with no further send; its hold stays at worst case (w_ue) in the journal. A cell with nothing
  held resumes from its last checkpoint (MG-1150 cell checkpoint) under the same cell id and order position. A kill
  during workspace creation (no reservation, no checkpoint) restarts the cell in a new empty workspace (MG-1150 rule).
- **Rationale**: no-resend and no-retry rules (CLAUDE.md, design v6.9 §11 "never rerun"); F0 row 7 and RP-202 rows 3
  and 7.

## R5. Operator output and the Q scan

- **Decision**: one `OperatorSink` writer whose record type has only pooled cost (micro-USD), block index, cell
  progress (cells done / total), stop class and time; per-arm facts and Q go only to MG-1134 sealed records. The scan is
  a separate command so it checks the output, not the writer. Pinned list `tests/fixtures/ne6/q-fields.txt`: one name
  per line (`Q1`..`Q11`, `Q`, and the per-arm Q count names taken from MG-1134's sealed cell record, defaults `q_count_gen`, `q_count_pplus`,
`q_pass_count` only if MG-1134 defines none); its sha256
  is pinned in the CTest script. Matching: a whole name (letters, digits, `_` boundaries) as a JSON object key, or
  followed by optional spaces and `=` or `:`; case-sensitive. Plain string search, no regular expressions in the
  documented interface.
- **Rationale**: Clarification 2; design v6.9 §11 (Q sealed until the last end record) and §12 m14.
- **Alternatives considered**: scanning for any digit after "Q" (false hits on block names); trusting the writer type
  alone (no evidence for reviewers).

## R6. Kill points in tests

- **Decision**: a test-only hook `--test-kill-at <point>` (inert unless given), points `before_reserve`,
  `after_reserve`, `after_dispatch`, `after_settle`, `holding_lock`; at the point the target process calls
  `platform::terminateNow` (a real kill, no flush) as the existing run-all journal pause hook does for its stages. The
  `--test-kill-at` hook for `child:<point>` makes the mock child end itself; for `driver:<point>` the driver ends.
- **Rationale**: deterministic, no timing races, matches the existing hook pattern in tools/evidence/journal.h.
