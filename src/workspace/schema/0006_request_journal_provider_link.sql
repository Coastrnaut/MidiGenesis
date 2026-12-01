-- MidiGenesis workspace schema, migration 0006 (integration of MG-340 request journal with the MG-485 provider budget
-- ledger). Applied inside one transaction after 0005. Adds one nullable link column: a journal entry whose money
-- reservation is held by a provider ledger attempt names that attempt, so a dispatched request is charged once (by the
-- ledger row) and the journal view reads the charge from it instead of keeping its own copy. At most one journal entry
-- links a given provider attempt. No existing row changes (the column starts NULL everywhere).
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 6;

ALTER TABLE request_journal ADD COLUMN provider_attempt_id TEXT REFERENCES provider_attempts (id) ON DELETE RESTRICT;
CREATE UNIQUE INDEX request_journal_provider_attempt ON request_journal (provider_attempt_id);
