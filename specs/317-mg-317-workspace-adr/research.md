# Research: MG-317 Workspace ADR

All web sources read 2026-11-30 (official pages only); local observations made on the owner's development host
without downloads. Full entries: docs/research/sources.json S360..S377.

## R1 Local availability (observed, no download)

| Candidate | Location class | Observed version | Method |
|---|---|---|---|
| SQLite bundled in Qt QSQLITE plugin | Qt 6.11.1 msvc2022_64 distribution | 3.53.0 (source id dated 2026-04-09) | ASCII scan of the plugin binary for the SQLite source-id string |
| Windows SDK system SQLite (winsqlite3) | Windows SDK 10.0.26100 header/import lib + System32 DLL | DLL file version 3.53.4 | file version resource of the system DLL; header/lib presence |
| Python sqlite3 module | Python runtime on PATH | 3.49.1 | `sqlite3.sqlite_version` |
| Vendored SQLite amalgamation | repository / Qt / Visual Studio trees | absent | filename search for sqlite3.h (none outside the SDK's winsqlite3.h) |

- Decision: use the Qt-bundled SQLite through Qt Sql in a separate service library; Python sqlite3 is a test-time
  oracle for DDL execution only.
- Rationale: it is the only pinned build available offline (pinned by the project's Qt distribution); the project
  already links Qt6::Sql in mg_qtsupport (library DB).
- Alternatives considered: Windows SDK winsqlite3 (Qt-free, C API including backup, but version follows Windows
  servicing, so not pinned and differing across hosts); vendored amalgamation (best option for a Qt-free CLI/MCP,
  public domain S364, but requires an approved download; held for owner decision).

## R2 Durability configuration

- Decision: `journal_mode=WAL`, `synchronous=FULL`, `foreign_keys=ON` set per connection outside transactions and
  read back; `BEGIN IMMEDIATE` for the single writer; busy timeout; minimum effective version 3.37.0 (STRICT).
- Rationale: S361 (FULL is durable in WAL; NORMAL may roll back after power loss), S362 (foreign keys off by default,
  no-op inside a transaction), S376 (IMMEDIATE avoids mid-transaction SQLITE_BUSY upgrades), S377 (STRICT 3.37.0),
  S368 (synchronous OFF risks corruption; drives may lie about sync, so no hardware-level guarantee).
- Alternatives: synchronous NORMAL (faster, loses durability) rejected for acknowledged commits.

## R3 Backup

- Decision: `VACUUM INTO` a new file, then `PRAGMA integrity_check` and blob hash verification of the copy.
- Rationale: S368 lists VACUUM INTO, the backup API and sqlite3_rsync as safe live-database copies; copying the live
  file during a transaction can produce a corrupt mix. The C backup API (S363) is not reachable through Qt Sql
  without SQLite headers.
- Alternatives: online backup API (requires the C API path); file copy (unsafe).

## R4 Placement and threading

- Decision: Qt-free contracts in mg_core `workspace` module; adapter `mg_workspace_qt` (later feature) with one
  thread-owned writer connection and per-thread reader connections.
- Rationale: Qt SQL connections must be used only from the creating thread (S366); WAL readers do not block the
  writer (S360); same-host only (S360, S374).

## R5 Bounds

- Decision: payload size bounds enforced in the application and by CHECK constraints in DDL (no runtime
  sqlite3_limit through Qt Sql).
- Rationale: S369 (default 1e9 byte BLOB limit; lowering recommended for hostile input).

## R6 Identity and hashing (input to MG-318..MG-321)

- UUIDs per RFC 9562 (S367), never security capabilities (section 8); SHA-256 (S371) content hashes with type
  header in the style of Git objects (S372); hashes are integrity names, not authorization (S373 background).
- Canonical JSON: the existing core serializer (sorted keys) is the canonical form; RFC 8785 (S370) informs the
  rules (no whitespace, deterministic ordering) without claiming JCS conformance.

## R7 Files plus journal (existing v1)

- The current .mgproj + MGJ1 recovery journal (src/core/project.cpp) has per-record SHA-256 torn-tail detection but
  no multi-record transactions, no referential integrity, and flush-only durability (autocreator.md section 2).
  Retained as import/export format; rejected as the authoritative store.
