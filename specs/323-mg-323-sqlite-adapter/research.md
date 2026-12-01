# Research: MG-323 SQLite adapter

Sources: S470 (QSqlDatabase), S471 (Qt SQL drivers, QSQLITE options), S472 (QSqlQuery), S478 (Python sqlite3), plus
ADR R3-0001 sources S360-S362, S376, S377. Note: docs/round3/research/mg-323-sqlite-adapter.md.

- Decision: Qt Sql QSQLITE (ADR decision B). Rationale: present and pinned with Qt; no download. Alternative A
  (vendored amalgamation) awaits an owner decision.
- Decision: unique connection name per store, created/used/removed on the owning thread. Rationale: S470 thread rule.
- Decision: connect options `QSQLITE_BUSY_TIMEOUT=<ms>;QSQLITE_OPEN_NOFOLLOW` (+ `QSQLITE_OPEN_READONLY`). Rationale:
  S471; explicit timeout, refuse symlinked paths.
- Decision: pragmas set then read back (`journal_mode` must return `wal`, `synchronous` 2, `foreign_keys` 1).
  Rationale: S361/S362 (foreign keys are per connection and silently off otherwise).
- Decision: migrations executed statement by statement (S472: one statement per exec) inside BEGIN IMMEDIATE, then a
  `schema_migrations` row with the pinned hash. Rationale: no partial schema.
- Decision: engine error mapping by SQLite primary result code (nativeErrorCode & 0xff): 5/6 busy, 13 full,
  3/8/14/23 permission, 11/26 corrupt, 19 constraint, 10 io. Rationale: typed, actionable errors (FR-008).
- Decision: independent oracle with Python sqlite3 in read-only URI mode (S478). Rationale: different binary and
  engine version than Qt's; checks hashes with hashlib, not with project code.
