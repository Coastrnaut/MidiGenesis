# Research: MG-322 Workspace service API

Sources: new S473 (SQLite isolation, read 2026-11-30); already registered S376 (SQLite BEGIN TRANSACTION), S366 (Qt
threads and SQL), S367 (RFC 9562 section 8), S373 (Git hash transition). Note: docs/round3/research/
mg-322-workspace-service-api.md.

- Decision: compare-and-commit inside the write transaction (re-read head, compare token, write). Rationale: S376 -
  one write transaction at a time, taken up front with BEGIN IMMEDIATE, so the head cannot move between check and
  write. Alternative: check before beginning the transaction (rejected: check-then-act race).
- Decision: storage port with reader/transaction objects. Rationale: the adapter (MG-323) maps them onto SQL
  transactions on a thread-owned connection (S366); the core stays Qt-free. Alternative: service talks SQL text
  (rejected: core would embed an engine dialect and could not be tested without a database).
- Decision: caller identity bound by the host, never read from the command payload. Rationale: identifiers and
  hashes are not authorization (S367 section 8, S373); a payload claim is attacker-controlled for MCP.
- Decision: full proposed envelope per change, plus a score shorthand. Rationale: reuses MG-320 envelope validation
  and hashing; no new music compiler; manual edits detach an attached plan (ADR "Commit path").
- Decision: refuse no-op commits except restore/undo/redo/merge. Rationale: keeps history meaningful; reversible.
- Decision: lock-summary changes only by a person with kind lock_change, undo, redo or restore; agents never.
  Rationale: autocreator.md section 5 (locks are user control; no agent change to accepted main without approval).
