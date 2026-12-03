# MG-350 Disk failure handling: research notes

Round 3 research note (one file per feature). New sources S706 and S707 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetches). Claims are paraphrased. Nothing
was downloaded or committed. Existing sources reused: S368 (how to corrupt), S369 (limits, maximum page count) and the
registered SQLite result-code page.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S706 | Microsoft "System Error Codes (0-499)" | ERROR_ACCESS_DENIED, ERROR_WRITE_PROTECT, ERROR_WRITE_FAULT, ERROR_SHARING_VIOLATION, ERROR_LOCK_VIOLATION, ERROR_HANDLE_DISK_FULL, ERROR_DISK_FULL | Windows distinguishes access denied, write protection, write faults, sharing and lock violations and a full disk. | Many causes share one user action, so six user-facing kinds with plain actions are enough. | Raw codes; one generic message. | `core.workspace_disk_fault_standalone` |
| S707 | SQLite "File Locking And Concurrency in SQLite Version 3" | 3.0; 4.0-4.1; 5.0; 6.0 | Lock states; a writer that cannot get its lock gets SQLITE_BUSY while readers continue; hot journals; how databases get corrupted. | A second connection holding the write lock reproduces a locked song file for real. | Simulated busy only. | `test_workspace_disk_faults` |

## Design summary

`mg::ws::classifyStoreFailure` maps the adapter's typed store errors (`ws.store.disk_full`, `permission`, `busy`,
`io`, `corrupt`, and health/read-only causes) to a kind, a plain message and an action, without paths.
`writeRecoveryCopy` writes the music shown in the editor (including the unsaved change) as a new project file in a
folder outside the song folder, never overwriting (a numbered name when the second is taken). The studio's save badge
tooltip names the reason, Edit > Retry save and Edit > Save Recovery Copy...; the save stays failed (sticky) and paid
work stays paused until a retry succeeds (MG-337/MG-342 behavior, verified here per fault kind).

Fault injection: disk full is a REAL engine error (the connection's maximum page count set to the file's size); locked
is REAL (a second connection holds the write lock); permission denied is REAL (read-only file attribute); the I/O error
is SIMULATED at the commit statement because no failing drive is available.

## Observed result (this host, 2026-12-01)

See .autonomy/evidence/MG-350/.

## Limits

No physically full or failing drive, no network share disconnect. A read-only file may be refused at open rather than at
the save; both are typed and leave the stored history unchanged.
