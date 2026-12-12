# Research: MG-1079 amendment 003

## R1. Lock

- **Decision**: `mg::platform::NamedProcessLock` named `mgjournal-<first 32 hex of sha256(canonical path)>`, taken with
  `acquire(false)` polled every 10 ms for at most 30 s (`journal.lock_timeout`). The canonical path is
  `weakly_canonical(absolute(path))`, lower-cased on Windows.
- **Rationale**: the platform lock already exists (Windows named mutex, POSIX flock) and is released by the system when
  the holder dies, which covers the killed-child case. A name from the canonical path makes two spellings share one lock.
- **Alternatives**: a lock file next to the journal with create-exclusive (stale after a kill; rejected); byte-range
  locks on the journal itself (different semantics per platform; rejected).

## R2. Durable append

- **Decision**: new `mg::platform::appendDurable(path, bytes, options)`: Windows `CreateFileW(FILE_APPEND_DATA,
  OPEN_ALWAYS)`, `WriteFile`, `FlushFileBuffers`; POSIX `open(O_WRONLY|O_APPEND|O_CREAT)`, `write` loop, `fsync`. Codes
  `io.open`, `io.write` (short write), `io.flush`, `io.disk_full` (`ERROR_DISK_FULL`/`ERROR_HANDLE_DISK_FULL`, `ENOSPC`).
  A test-only option plants each failure (`failAt`) and a short write (writes the first half of the bytes, then fails).
  The journal maps them to `journal.io_open`, `journal.io_write`, `journal.io_flush`, `journal.disk_full`.
- **Rationale**: saveAtomic rewrites the whole file (too slow per request and racy with readers); the journal needs a
  true append with a device flush.
- **Alternatives**: std::ofstream plus flush (no device flush; rejected).

## R3. State by replay

- **Decision**: every mutating call replays the whole file under the lock to rebuild S, H, R per pot, then checks and
  appends. No in-memory state survives between calls. A line that does not parse, lacks a field, refers to an unknown
  id or repeats a settlement is quarantined (copied with its line number into `<journal>.quarantine`, once per line
  number) and counted; a reserve line that parses but whose later lines are corrupt keeps its amount in H (worst case).
- **Rationale**: replay under the lock is the simplest way to see other processes' writes; journals are small.
- **Alternatives**: an index file (second source of truth; rejected).

## R4. Crash points

- **Decision**: states follow from the last line per id: `reserve` only → R; `dispatch` without `settle` → H
  (uncertain, worst case); `settle` → S (cost) and out of H; a block's `release` → R minus the remainder. The test
  child terminates itself with `terminateNow` right after each of the four points; a planted half line covers a crash in
  the middle of a write.

## R5. Arithmetic

- **Decision**: all sums are int64 micro-USD with checked add/multiply (`journal.overflow`); kappa is a rational
  num/den (1 <= num/den, den > 0); the pot rule `Cap - [kappa(S+H) + R] >= m` is evaluated as
  `Cap*den - (num*(S+H) + R*den) >= m*den` in checked 64-bit (overflow refuses). Prices are recorded as rationals of
  micro-USD per token (`"4/1"`, `"1/5"`), the cost helper rounds up `ceil(tokens*num/den)` once per request.

## R6. Validation tool wiring (minimal)

- **Decision**: a lazy per-spend-file journal (`<spend file>.journal`, created on first use with one pot = the share,
  cap = the share cap, global cap = the profile's combined cap or the share cap, kappa 1/1, an `opening` settled line
  with the spend file's current total). In the Claude branch, after the existing checks pass and before the dispatch
  record: `reserveRequest` then `dispatch`; after the reply: `settle` with the charged micro-USD (`uncertain` when sent
  without known cost, `rate_limited` for 429, `spend_refused` for a billing refusal, `not_sent` when failed before
  sending). A journal refusal halts with `budget.over_share` (pot) or `budget.over_combined` (global), a journal I/O or
  lock error halts with the journal code; nothing is sent. The existing spend-file check stays, so a binary without the
  journal (the frozen bin-root) writing the same spend file is still seen.
- **Rationale**: keeps the S1-shared file's diff small and every record byte-identical.

## R7. NE6 seam

- **Decision**: `openBlockJournal(params)` opens `params.journalPath` (must exist; `journal.not_found` otherwise) and
  wraps `reserveBlock`/`releaseRemainder`; refusals pass through as `ne6.block_refused` with `journal_code`.

## R8. B2 zero-send fixture run

- **Decision**: the quickstart's step runs the built `mg_budget_journal_check` and the validation tool in `--mock` mode
  against a fixture journal; both report 0 sends; the log goes to `evidence/b2-zero-send.md`. If the validation tool's
  mock route does not reach the Claude branch, the B2 record names the journal test's own child processes as the
  exact-binary zero-send run and the validation-tool half stays open for the next gate (divergence note).
