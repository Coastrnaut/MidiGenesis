# MG-344 Checkpoint compaction: research notes

Round 3 research note (one file per feature). New sources S644 and S645 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-11-30, read-only page fetches). Reused: S360 (write-ahead
logging), S361 (pragma reference). Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S644 | sqlite3_wal_checkpoint_v2 | Checkpoint modes; SQLITE_BUSY | PASSIVE never waits; FULL/RESTART/TRUNCATE wait for readers and block new writers while pending; TRUNCATE resets the journal file; busy folds return progress counts. | A passive fold plus a reset fold limited to a 50 ms busy timeout on a separate connection bounds the journal without stalling edits; partial folds are "deferred". | FULL/RESTART; automatic fold only. | `test_workspace_journal`, `core.workspace_journal_maintenance_standalone` |
| S645 | PRAGMA journal_size_limit / wal_checkpoint | the three pragmas | Caps the leftover journal after a reset; the pragma fold returns busy, log and folded frames; automatic fold at 1000 pages. | Set and read back 64 MiB at every writable open. | Unlimited; zero. | `test_workspace_journal` readOnlyAndPragma |
| S360 (reused) | Write-Ahead Logging | Checkpointing; Concurrency | Readers keep a snapshot; a reader on an old snapshot prevents the journal from being reset. | Report "deferred" and a "journal large" warning instead of waiting. | Waiting for readers. | `test_workspace_journal` readersDeferWithoutBlocking |

## Design summary

The write-ahead journal next to the song database is folded back by engine checkpoints only: no VACUUM, no deletion of
versions, checkpoints, events or any row. A Qt-free policy decides from the measured journal size (nothing below 4 MiB,
passive from 4 MiB, reset from 64 MiB, at most every 30 s); a Qt-free `JournalMaintainer` runs it on its own thread with
its own store connection, so the studio thread only posts a request (returns at once) and later reads a report. Busy or
partial folds are reported as deferred; the maintainer has no access to the save status, so maintenance can neither
claim nor hide "saved". At writable opens the adapter sets and reads back `journal_size_limit = 64 MiB`. The studio runs
a maintainer for a writable write-ahead-log workspace and shows a plain status message when the journal stays at or
above 256 MiB.

## Observed result (this host, 2026-12-01)

Real SQLite files: 300 versions plus draft checkpoints; a passive fold with no readers folded every journal page and a
reset fold left a 0-byte journal; the content hash of every version and the branch and event counts were equal before
and after, read through an independent read-only connection. With a second connection holding an old snapshot the
request returned in under 50 ms, an edit committed during maintenance, the reset fold reported deferred and "journal
large" (warning size 1 byte in the test), the reader still saw its old snapshot, and after it closed the next run reset
the journal. The core check showed the same contract with a scripted store (one queued request, busy errors deferred,
save status unchanged). See .autonomy/evidence/MG-344/.

## Limits

Process-level only; no power-cut or hardware claim. Timing of the request is measured on this host only. The
maintainer does not shrink the main database file (no VACUUM) and does not remove old draft checkpoints (retention is
out of scope).
