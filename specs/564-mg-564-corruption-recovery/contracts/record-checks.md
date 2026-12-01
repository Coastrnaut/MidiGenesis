# Contract: record well-formedness in the integrity report (MG-564)

`Result<std::vector<std::string>> SqliteWorkspaceStore::integrityProblems()` additionally runs one constant statement per
schema column (src/workspace_qt/sqlite_store.cpp, `kRecordChecks`):

- every timestamp column (`*_at`, 32 columns over migrations 0001..0008) must match
  `[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}.[0-9]{3}Z` (NULL allowed where the schema allows it);
- every non-empty JSON column (sessions.policy, tasks.read_set, tasks.write_set, candidates.metrics, candidates.provenance, events.payload,
  prompt_history.brief_json) must satisfy `json_valid` (the record types use an empty string for "not set").

Each failing column adds `record_check: malformed <table>.<column> in <n> row(s)`. Callers already treat any problem as
"integrity problems" (health guard refuses writes, backups and restores refuse). No schema change.

Limit: a change that keeps a value well-formed (for example one digit for another in a timestamp, or a letter inside a
name) in a column not covered by a content hash is not detectable without per-record checksums.
