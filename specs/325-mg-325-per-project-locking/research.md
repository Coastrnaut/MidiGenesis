# Research: MG-325 Per-project locking

Sources: S474 (LockFileEx), S475 (CreateFileW), S476 (QLockFile), S471 (QSQLITE read-only open). Note:
docs/round3/research/mg-325-per-project-locking.md.

- Decision: OS byte-range lock (LockFileEx, exclusive, fail immediately). Rationale: S474 - the OS releases locks of a
  terminated process, so a crashed holder can never keep the workspace locked and liveness needs no PID check.
  Alternative: QLockFile (S476) - rejected as primary because tryLock deletes locks it judges stale by PID/name, PID
  reuse can mislead, and the file records the host name.
- Decision: lock range beyond end of file, description at offset 0, file shared for read/write (S475 share mode).
  Rationale: the second instance must read the holder description to explain the read-only open.
- Decision: description JSON `{"schema":"mg.workspace.lock/1","pid","app","appVersion","startedAt","session","state"}`.
  Rationale: diagnosis without personal data.
- Decision: read-only fallback opens the SQLite store with QSQLITE_OPEN_READONLY (S471, MG-323).
- Decision: OS release after kill can lag (S474 Remarks); callers retry; tests retry up to 5 s.
