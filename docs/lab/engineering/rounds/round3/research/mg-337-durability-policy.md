# MG-337 Durability policy: research notes

Round 3 research note (one file per feature). New sources S550, S551 and S552 are registered in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md; each was read live on 2026-11-30 as a read-only page
fetch. Reused: S360 (WAL), S361 (pragma statements: journal_mode, synchronous), S368 (how to corrupt), S459 (atomic
commit). Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S361 (reused) | SQLite pragma statements | PRAGMA journal_mode; PRAGMA synchronous | journal_mode returns the mode actually in effect; FULL syncs at the critical moments and in WAL mode makes commits durable; EXTRA is stronger. | Read every setting back and classify the effective values, never the requested ones. | Trust the request (rejected: silent no-op, e.g. an in-memory target stays "memory"). | `test_workspace_durability` memoryTargetRefused |
| S459 (reused) | SQLite atomic commit | Rollback journal commit sequence | The rollback-journal design commits atomically with synced journal and database writes. | A rollback journal with synchronous FULL is an acceptable, explicitly chosen fallback. | Automatic fallback (rejected: hides a behaviour change). | simulatedWalRefusal |
| S550 | SQLite result and error codes | Sections 2 and 6 | The low 8 bits give the primary code (BUSY, IOERR, FULL, CANTOPEN, READONLY). | Typed save failures from primary codes keep the status actionable. | Raw messages (rejected: unstable, may contain paths). | faultAtCommitIsSticky |
| S551 | Microsoft Learn, FlushFileBuffers | Remarks | Writes go to OS buffers first; a flush pushes one file's buffered data to the device; disk caching complicates guarantees. | Claim process-level durability only. | Zero-loss claim (rejected). | limits below |
| S552 | Pillai et al., OSDI 2014 | Abstract | Crash consistency depends on file-system persistence properties that vary; 60 vulnerabilities found in 11 applications. | Rely on one verified transactional engine instead of hand-written multi-file protocols. | Own journal (rejected). | MG-338 fault matrix |

## Decision summary

- Durable: WAL + synchronous FULL/EXTRA + foreign keys on. Fallback: rollback journal DELETE + FULL/EXTRA + foreign keys,
  only with the explicit `allowRollbackFallback` option. Everything else is refused (`ws.store.durability` for the
  journal mode, `ws.store.pragma` for synchronous or foreign keys). Read-only opens report and write nothing.
- Each writable open appends a `durability.verified` event (engine, journal mode, synchronous, foreign keys, class,
  warnings; never the path). UNC paths add a `network_location` warning (pure text check).
- The save status reaches "saved" only from a successful commit result; failures are sticky and make critical
  persistence unavailable until a later commit succeeds.

## Limits (observed vs not claimed)

- Observed on this host: the effective modes through Qt 6.11.1 QSQLITE (SQLite 3.53.0) and a fault injected at the
  final COMMIT statement (test hook) inside one process.
- Not observed and not claimed: power-cut behaviour, drive cache behaviour, network share behaviour, mapped network
  drive letters, cloud-sync folders. The rollback-journal fallback on a real file is reached through a test option
  that simulates a WAL refusal; the in-memory target is the only unsimulated refusal tested.
