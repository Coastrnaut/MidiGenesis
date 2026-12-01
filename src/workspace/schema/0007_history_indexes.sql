-- MidiGenesis workspace schema, migration 0007 (MG-546 database scale). Applied inside one transaction after 0006.
-- Additive indexes only: the store's lookups on tables that grow with history must not read the whole table or sort it
-- (measured with EXPLAIN QUERY PLAN by tests/tools/workspace_scale_bench.cpp on schema 6):
--   latest checkpoint of a branch   WHERE branch_id = ? ORDER BY created_at DESC, rowid DESC LIMIT 1   (sorted all of them)
--   latest event of a kind          WHERE kind = ? ORDER BY seq DESC LIMIT 1                           (scanned events)
--   proposals by status             WHERE status = ? ORDER BY rowid LIMIT ?                            (scanned proposals)
--   newest decisions                ORDER BY created_at DESC, rowid DESC LIMIT ?                       (scanned and sorted)
-- No table, column or row changes; nothing is deleted.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 7;

CREATE INDEX checkpoints_branch_created ON checkpoints (branch_id, created_at);
CREATE INDEX events_kind ON events (kind);
CREATE INDEX proposals_status ON proposals (status);
CREATE INDEX decisions_created ON decisions (created_at);
