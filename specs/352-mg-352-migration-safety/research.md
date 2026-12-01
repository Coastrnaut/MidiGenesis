# Research: MG-352 Migration safety

Sources (read-only page fetches on 2026-12-01; paraphrased). New: S770. Registered earlier and reused: S700 (MG-347),
S459.

- **S700 SQLite "VACUUM", section 2.1 "VACUUM with an INTO clause"** (re-read 2026-12-01): writes a consistent
  snapshot of the database to a new file and leaves the original unchanged; the target must not exist (or be empty);
  with synchronous NORMAL/FULL the output is synced; an interrupted VACUUM INTO can leave an incomplete output;
  presented as an alternative to the backup API for live databases.
- **S770 SQLite "ALTER TABLE", section 8 "Making Other Kinds Of Table Schema Changes"**: the schema rebuild procedures
  start a transaction and commit only at the end, so a structural change is applied as one unit.
- **S459 SQLite "Atomic Commit In SQLite", sections 1, 2, 4.2-4.6 and 9.2** (re-read 2026-12-01): a transaction
  appears atomic even across a process or OS crash or a power failure; after a crash the next open rolls back the
  incomplete transaction; this relies on the OS and disk honouring flushes, which is not always true (so process-kill
  tests do not prove power-cut safety).

## Decisions

- **Decision**: pre-migration safety copy with `VACUUM INTO`, verified on a second read-only connection, published by
  folder rename. **Rationale**: S700 (consistent snapshot, original unchanged; an incomplete output is possible, hence
  the staging folder, re-verification and rename). **Alternatives**: copying the file (rejected: misses write-ahead
  journal content and races with writers); the backup API (not exposed by Qt Sql).
- **Decision**: keep all pending migrations in one BEGIN IMMEDIATE transaction. **Rationale**: S770, S459.
- **Decision**: process-kill test plus failure injection at every statement; a power cut is reported as not validated.
  **Rationale**: S459 section 9.2.
- **Decision**: refuse newer schemas for both open modes before any pragma. **Rationale**: changing the journal mode
  rewrites header bytes; this build cannot interpret a newer layout.
- **Decision**: separate root `migration-backups/`. **Rationale**: MG-348 rotation and listing own `backups/`.
