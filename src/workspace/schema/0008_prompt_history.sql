-- MidiGenesis workspace schema, migration 0008 (MG-450 prompt history). Contract:
-- specs/450-mg-450-prompt-history/data-model.md. Applied after 0007 inside the same migration transaction.
-- The musician's own musical instructions (the brief) recorded each time work is started, with the branch and the
-- branch head version current at that moment. User-authored data, independent of provider transcripts and audit.
-- Erasing an entry keeps the row as a dated marker with empty text (secure_delete overwrites the old content); it never
-- touches revisions, branches, sessions, tasks, candidates, proposals, decisions, audit rows or transcripts.
-- Additive only: no existing table, column or row changes.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 8;

CREATE TABLE prompt_history (
    seq          INTEGER PRIMARY KEY,
    branch_id    TEXT    NOT NULL REFERENCES branches (id) ON DELETE RESTRICT,
    revision_id  TEXT    NOT NULL REFERENCES revisions (id) ON DELETE RESTRICT,
    source       TEXT    NOT NULL CHECK (source IN ('plan', 'quick_start', 'reuse')),
    prompt_text  TEXT    NOT NULL CHECK (length(CAST(prompt_text AS BLOB)) <= 16384),
    brief_json   TEXT    NOT NULL CHECK (length(CAST(brief_json AS BLOB)) <= 65536),
    created_at   TEXT    NOT NULL CHECK (length(created_at) = 24),
    erased_at    TEXT    CHECK (erased_at IS NULL OR length(erased_at) = 24),
    CHECK (erased_at IS NULL OR (prompt_text = '' AND brief_json = ''))
) STRICT;
CREATE INDEX prompt_history_created ON prompt_history (created_at);
CREATE INDEX prompt_history_branch ON prompt_history (branch_id);
CREATE INDEX prompt_history_revision ON prompt_history (revision_id);
