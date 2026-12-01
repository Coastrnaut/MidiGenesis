# Research: MG-350 Disk failure handling

Sources (S706, S707; read-only page fetches on 2026-12-01; paraphrased):

- **S706 Microsoft "System Error Codes (0-499)"**: ERROR_ACCESS_DENIED (5), ERROR_WRITE_PROTECT (19), ERROR_WRITE_FAULT
  (29), ERROR_SHARING_VIOLATION (32), ERROR_LOCK_VIOLATION (33), ERROR_HANDLE_DISK_FULL (39), ERROR_DISK_FULL (112) are
  the Windows causes behind "permission", "locked", "I/O" and "full" failures.
- **S707 SQLite "File Locking And Concurrency in SQLite Version 3"** (sections 3.0, 5.0, 6.0): lock states; a writer that
  cannot obtain its lock gets SQLITE_BUSY while readers continue; hot journals; how databases get corrupted (failing
  locks, lying flushes, deleted journals).

Existing: S369 (limits; max_page_count), S368 (how to corrupt), rescode page (result codes, already registered).

## Decisions

- **Decision**: four user-facing fault kinds plus corrupt/other, mapped from the adapter's typed codes (which come from
  SQLite primary result codes). **Rationale**: S706 shows many OS codes collapse to the same user action (free space,
  check permissions, close the other program, check the drive).
- **Decision**: inject faults for real where possible: `max_page_count` for "full" (the engine raises its genuine full
  error), a second connection holding the write lock for "locked" (S707 BUSY path), the read-only attribute for
  "permission"; the I/O error is simulated at the commit statement because a real failing device is not available.
- **Decision**: a recovery copy is an ordinary project file in another folder, never in the failing workspace folder.
  **Alternative**: a second workspace database (rejected: same failure modes, heavier).
