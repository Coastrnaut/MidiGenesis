# Research: MG-353 Portable archive

Sources (read-only page fetches on 2026-12-01; paraphrased). New: S771. Reused: S700 (VACUUM INTO, MG-347).

- **S771 PKWARE APPNOTE.TXT, ZIP File Format Specification 6.3.10 (2022-11-01)**, sections 4.3.6 (overall layout:
  local header + data per file, then central directory, then end record), 4.3.7 (local file header), 4.3.12 (central
  directory header), 4.3.16 (end of central directory record), 4.4.2 (version made by: upper byte host, 3 = UNIX),
  4.4.4 (flag bits: 0 encryption, 3 data descriptor, 11 UTF-8 names), 4.4.5 (method 0 = stored), 4.4.7 (CRC-32),
  4.4.15 (external attributes depend on the host), 4.4.17.1 (names: relative, no drive or device letter, no leading
  slash, forward slashes only).
- **S700** (MG-347): the engine snapshot is consistent and written by the engine; MG-347 switches the copy to the
  rollback journal.

## Decisions

- **Decision**: stored-only ZIP subset written by own Qt-free code. **Rationale**: S771 4.3.6/4.3.7/4.3.12/4.3.16
  are enough for a readable container; stored entries make sizes exact and remove decompression bombs by construction.
  **Alternatives**: Qt's private zip classes (private API, Qt-dependent), a vendored compression library (new
  dependency), a custom binary format (no standard tool could list it).
- **Decision**: CRC-32 per entry (S771 4.4.7) plus SHA-256 per entry in `mgarchive.json`. **Rationale**: CRC catches
  transfer damage while extracting; SHA-256 binds entries to the manifest.
- **Decision**: UTF-8 flag on every entry, forward-slash relative names (S771 4.4.4, 4.4.17.1).
- **Decision**: reuse MG-347 `createBackup` for the snapshot (S700) so transcripts are scrubbed and the copy verified
  by the same code as backups.
- **Decision**: publish without replacement (hard link with the final name, which fails when it exists).
