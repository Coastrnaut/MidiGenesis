# MG-325 Per-project locking: research notes

Round 3 research note (one file per feature). Sources S471, S474, S475 and S476 are registered in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md. Each was read live on 2026-11-30 as a read-only page
fetch. Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S474 | Microsoft, LockFileEx | Parameters (dwFlags); Remarks | An exclusive, fail-immediately byte-range lock is available, even beyond end of file. The OS releases a process's locks when it ends, possibly after a short delay. | Ownership is the OS lock on one byte at offset 2^40 of `workspace.lock`. A crash cannot leave a permanent lock. A description that still says "held" without a live lock means the previous session crashed. | A lock file whose presence means "locked" (rejected: crashes leave false locks). PID liveness (rejected: PIDs are reused). | `test_workspace_lock` killedHolderIsDiagnosedNotStuck |
| S475 | Microsoft, CreateFileW | dwShareMode, dwCreationDisposition | The share mode decides which other opens may coexist. OPEN_ALWAYS opens or creates. | The lock file is shared for read/write so the second instance can read the holder description while the range lock decides ownership. | Share mode 0 (rejected: the diagnosis could not be read). | secondInstanceIsReadOnlyAndHandoffIsExplicit |
| S476 | Qt 6, QLockFile | Detailed Description; Limitations; setStaleLockTime; removeStaleLockFile | QLockFile judges staleness by PID, name and time, deletes stale files in tryLock, and records the host name. | Reuse only its holder-description idea, without the host name. Never delete another session's lock. | QLockFile with staleLockTime 0 (viable fallback, not chosen). | descriptionHasNoPersonalDataAndUnreadableIsReported |
| S471 | Qt 6, SQL Database Drivers (QSQLITE) | Connection options | QSQLITE_OPEN_READONLY opens a database read-only. | A second instance gets a read-only store (MG-323) that refuses every write and never modifies the file. | A writable second connection relying on SQLite busy handling (rejected: two writer instances). | secondInstanceIsReadOnlyAndHandoffIsExplicit |

Observed on this host (2026-11-30, test output): after the holder process was killed, the next open became the writer
in 19 ms. The 5 s retry bound was not needed. Not covered: network shares and cloud-sync folders (out of scope per ADR
R3-0001).
