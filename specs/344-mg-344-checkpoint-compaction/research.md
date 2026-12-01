# Research: MG-344 Checkpoint compaction

## R1 Fold modes
- Decision: PASSIVE fold from 4 MiB (never waits, never invokes the busy handler); TRUNCATE only from 64 MiB and only on
  the maintenance connection with a 50 ms busy timeout; FULL/RESTART unused.
- Rationale: S644 (sqlite3_wal_checkpoint_v2): PASSIVE folds as many frames as possible without waiting; FULL, RESTART
  and TRUNCATE wait for readers and block new writers while pending, and when the busy handler gives up they fall back
  to a passive fold and report busy. A long busy timeout on the maintenance connection would therefore hold the
  studio's writes; a short one turns reader contention into a quick "busy" (deferred) answer.
- Alternatives: rely only on the engine's automatic passive fold at 1000 pages (rejected: never resets the file, so the
  journal can stay large after a long reader); TRUNCATE with the default 5 s timeout (rejected: could stall edits).

## R2 Size cap
- Decision: `PRAGMA journal_size_limit = 64 MiB`, set and read back at open.
- Rationale: S645 (PRAGMA journal_size_limit): after a checkpoint resets the log, a leftover file larger than the limit
  is truncated to it; the default is no limit.

## R3 No history deletion
- Decision: maintenance issues only `wal_checkpoint`; no VACUUM, no DELETE. Proof: counts and content hashes of every
  stored version and counts of branches, checkpoints and events before/after, from an independent connection.
- Reuse: S360 (WAL: readers see a snapshot; checkpoints copy pages back; a reader on an old snapshot keeps the WAL from
  being reset), S361 (pragma reference).

## R4 Never block the studio / never fake "saved"
- Decision: own thread + own connection; one queued request; `run()` returns a shared future at once; the maintainer
  has no SaveTracker. Deferred = busy flag set or folded frames < log frames.
