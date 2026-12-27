# Research: MG-1334

## R1 Where streams live and who creates them
- Decision: `mg_evidence stream create --streams DIR --lane L --key-label LABEL --cap-usd C --approval TEXT [--clock T]`
  writes `DIR/L/stream.json`, `DIR/L/cap.json` and `DIR/L/ledger.jsonl` (BudgetJournal::create with kappa 1/1, global cap
  = C in micros, one pot named after the lane) in a temporary sibling folder and renames it into place, so a failure
  leaves nothing half-made.
- Rationale: one folder per lane mirrors the 12-10 reserve-build pattern (own ledger folder, mutex, cap file) on main,
  inside the registered-run tool the paid lanes use now.
- Alternatives: streams inside the studio key-ring ledger (real_validation `--stream`, Qt test tool; not on main and not
  the current lane route, rejected); one shared journal with per-lane pots (one file again, the AC-1 failure, rejected).

## R2 Key fence
- Decision: `create` reads every sibling `stream.json` under DIR and refuses `key_fenced` when one fences the same
  label (case-insensitive compare); the preflight additionally refuses `key_fenced` when the profile's `lane_keys` maps
  one label to two lanes.
- Rationale: both places a key can be shared are covered; labels only, so no key is read.

## R3 Preflight step
- Decision: in `checkProfile`'s paid branch, after the existing `wrong_key` checks and before `readSpend`: if the
  profile has `stream`, read `stream.json` and `cap.json` in the spend journal's folder (`stream_unreadable` when missing
  or invalid); refuse `stream_shared_ledger` when the record's lane differs from the profile's `stream` or `lane`, or the
  journal file name is not the record's ledger; `stream_key_mismatch` when the record's key differs from the profile's
  `key`; `over_stream_cap` when `cap_usd` exceeds the cap file. Without `stream`: add the note
  `stream_unregistered: <lane> runs without a spend stream` and keep every existing check.
- Rationale: the preflight is read-only and runs before any work or spend (run_preflight.h header).

## R4 Run lock
- Decision: lock name `MidiGenesisSpendStream-<lane>` (`streamLockName`), `NamedProcessLock::acquire(false)`. `run` takes
  it right after argument parsing and before the output folder is created, when `--profile` names a `stream`; `run-all`
  takes it before the preflight call (runall.cpp:304) and passes `--stream-held yes` in the entries' `bins` (runall.cpp
  ~410). A `run` given `--stream-held yes` checks with a non-blocking acquire on a fresh lock object that the lock is held
  by another process (acquire false, `createFailed()` false) and refuses `stream_lock_not_held` otherwise; it then
  releases nothing (it never took it). Codes: `stream_busy`, `stream_lock_unavailable`, `stream_lock_not_held`.
- Rationale: one holder per stream; run-all's children cannot deadlock on their parent's lock.
- Alternatives: lock inside the preflight (the preflight must stay read-only and short-lived, rejected); file-based lock
  in the stream folder (left behind after a crash, rejected; NamedProcessLock is released with the process).

## R5 Lock check
- Decision: `stream lock-check --streams DIR [--lane L ...]` tries each lane's lock without waiting (free or busy), then,
  holding A's lock on the main thread, tries A from a second thread (must fail: exclusive) and every other lane from the
  second thread (must succeed while A is held: independent); it releases everything before it exits and prints one
  JSON report. Names are compared pairwise.
- Rationale: a named mutex is re-entrant per thread on Windows and flock is per open file on POSIX, so two threads
  give a real second holder without starting a second process.

## R6 Show
- Decision: `stream show --streams DIR [--json]` lists each stream: lane, key label, cap, ledger file, lock name, lock
  free/busy (non-blocking try, released at once), used and remaining micros from a copy of the ledger (the `readSpend`
  pattern, run_preflight.cpp:215). Read-only.
