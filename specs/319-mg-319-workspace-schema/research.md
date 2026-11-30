# Research: MG-319 Workspace schema

Sources S360, S361, S362, S369, S377 (see docs/round3/research/workspace-storage.md).

- STRICT tables (S377): type enforcement in the engine; requires SQLite >= 3.37.0 (Qt bundle 3.53.0 observed,
  Python oracle 3.49.1). Alternative flexible typing rejected (silent coercion).
- Foreign keys (S362): every reference declared with an explicit parent key, child-key index and ON DELETE RESTRICT;
  cycles (branch head <-> revision branch) DEFERRABLE INITIALLY DEFERRED so one commit can create both. Alternative
  CASCADE rejected (would delete history).
- Pragmas (S361): only application_id and user_version belong to the file; foreign_keys, journal_mode, synchronous
  are per connection and set by the adapter. schema_migrations records each migration with its SHA-256.
- Bounds (S369): CHECK(length(...)) on every TEXT/BLOB column because Qt Sql cannot lower sqlite3_limit; blobs
  64 MiB.
- Embedding: build-time byte array (MSVC string literal size limit; no runtime file reads); LF normalisation so the
  pin is checkout-independent.
- Independent oracle: Python sqlite3 executes the DDL (test-time only) - separate engine build from the runtime's
  Qt-bundled SQLite.
