# Research: MG-349 Restore verification

Sources (S704, S705; read-only page fetches on 2026-12-01; paraphrased):

- **S704 SQLite "Database File Format" (1.3 The Database Header; 1.3.1, 1.3.14, 1.3.15)**: every database starts with
  the 16-byte header string "SQLite format 3\0"; user_version (offset 60) is set by PRAGMA user_version and unused by
  SQLite itself; application_id (offset 68) identifies the owning application.
- **S705 git-fsck documentation**: verifies object hashes and connectivity (objects referenced from reachable objects
  exist); `--connectivity-only` skips blob reads and so cannot detect blob corruption; fsck cannot repair, it points to
  backups or other copies.

## Decisions

- **Decision**: schema check from the manifest (user_version recorded from the copy) before opening; the adapter's own
  application-id and newer-schema refusal stays as the second line. **Rationale**: S704: application_id and
  user_version identify the file and its schema.
- **Decision**: decode every version (envelope and every blob it references, hash-verified) in addition to the engine
  integrity check and the blob re-hash. **Rationale**: S705: hash checks of stored objects do not prove that referenced
  objects exist; a full read of what each version references does. **Alternative**: integrity check only (rejected:
  foreign keys do not cover every envelope reference).
- **Decision**: restore only into a new folder via a staging folder rename; the backup and original are never opened
  writable. **Rationale**: autocreator.md section 5 "never overwrite original", "restore as new workspace".
