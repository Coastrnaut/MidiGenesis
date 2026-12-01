# Contract: SqliteWorkspaceStore (MG-323)

Header `include/midigenesis/workspace_qt/sqlite_store.h` (no Qt includes), library `mg_workspace_qt`.

```text
struct SqliteOptions { bool readOnly = false; int busyTimeoutMs = 5000; };
struct SqliteDiagnostics { std::string sqliteVersion, journalMode; int synchronous; bool foreignKeys;
                           std::int32_t applicationId; int userVersion; };
class SqliteWorkspaceStore final : public WorkspaceStore {
  static Result<std::unique_ptr<SqliteWorkspaceStore>> open(const std::string& utf8Path, SqliteOptions = {});
  Result<std::unique_ptr<StoreReader>> read() override;        // BEGIN; snapshot
  Result<std::unique_ptr<StoreTransaction>> write() override;  // BEGIN IMMEDIATE
  bool readOnly() const override;
  Result<SqliteDiagnostics> diagnostics();
  Result<std::vector<std::string>> integrityProblems();        // integrity_check, foreign_key_check, blob re-hash
};
```

Open errors: `ws.store.open` (cannot open, symlink, missing read-only file), `ws.store.engine` (< 3.37.0),
`ws.store.pragma` (effective setting differs), `ws.store.not_workspace` (foreign database or empty read-only file),
`ws.schema.newer`, `ws.schema.pin`, plus mapped engine errors.
Runtime errors: `ws.store.thread`, `ws.store.busy`, `ws.store.read_only`, `ws.store.disk_full`, `ws.store.permission`,
`ws.store.corrupt`, `ws.store.constraint`, `ws.store.io`, `ws.store.sql`, `ws.store.closed`, and the `ws.blob.*` codes.

Oracle contract (`tests/scripts/test_workspace_sqlite_oracle.py <fixture-exe> <work-dir>`): runs the fixture, opens
`<work-dir>/workspace.sqlite` with `mode=ro`, checks journal_mode wal, application_id 1296520011, user_version 1,
integrity_check ok, foreign_key_check empty, the MG-319 table set, schema_migrations hash equal to the pinned hash in
schema.h, every blob's name = SHA-256("mgblob1 <kind> <size>\0" + data), strictly increasing sequences, every branch
head chain reaching sequence 1, and the counts the fixture printed. Prints `workspace_sqlite_oracle: OK`.
