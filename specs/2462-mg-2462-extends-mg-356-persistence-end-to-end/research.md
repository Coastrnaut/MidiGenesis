# Research: MG-2462

## R1 Which list is "the candidate list"
- Decision: `RequestJournal::availableProposals` (include/midigenesis/workspace/request_journal.h:182), the list of
  pending proposals created by `recordReceipt` for a dispatched attempt.
- Rationale: it is the only candidate list tied to attempts: `ws::CandidateRecord::attempt` (store.h:190) and
  `StoreReader::candidateForAttempt` (store.h:391). The MG-363 `orch::listCandidates` is per task without attempts and
  already folds equal results (candidate_store.cpp:92). `availableProposals` has no caller in src/ outside
  request_journal.cpp today, so folding changes no current studio surface.
- Alternatives: add an attempt to the MG-363 event payload (rejected: callers in parallel_roles.cpp and variant_jobs.cpp
  do not hold attempts; would add a stored member).

## R2 Key resolution
- Decision: key(candidate) = follow `journalEntry(attempt)->retryOf` until empty, at most 64 hops; missing entry or no
  attempt -> the candidate is its own key (old route, FR-004).
- Rationale: retries are created with `retryOf` by RequestJournal::resolve and retry_policy.cpp (lines 262, 349, 401).

## R3 Fold order
- Decision: proposals in the store's order (oldest first); the first per key is listed, later ones counted.

## R4 Graceful vs killed
- Decision: the child takes an optional `graceful` argument: after reaching the stage it calls `ws::gracefulShutdown`
  (include/midigenesis/workspace/shutdown.h) with its CheckpointScheduler, prints READY with the fingerprint and note
  list, and exits normally. The killed run is reopened and `recoverSession` is called before comparing, so both runs
  pass the MG-357 restart rule.
- Compared: main head revision id and token, note sequence, pending queues = pending proposals (ids), pending request
  decisions (attempt ids), queued tasks (ids). Session statuses are not compared (a graceful close and a Recover may word
  the session's end differently), recorded in the contract.

## R5 Independent note reader
- Decision: `tests/support/independent_notes.h` reads the head revision's envelope blob from the SQLite file with plain
  Qt SQL and its own JSON walk to (track id, start, pitch, duration, velocity), sorted by (track, start, pitch); it does
  not call WorkspaceService or decodeEnvelope.
- Rationale: AC-3 asks for separate code; the MG-356 fingerprint compares ids only.
