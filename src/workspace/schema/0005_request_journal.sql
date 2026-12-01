-- MidiGenesis workspace schema, migration 0005 (MG-340 request intent journal; MG-341 in-flight outcomes).
-- Contract: specs/340-mg-340-request-intent-journal/data-model.md. Applied inside one transaction after 0001 (and after
-- any migrations numbered below 5). Adds one table keyed by attempt id; no 0001 table is altered, and nothing here
-- depends on migrations 0002-0004. Stores only a digest of each request, never request bodies, keys or paths.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 5;

CREATE TABLE request_journal (
    attempt_id      TEXT    PRIMARY KEY REFERENCES attempts (id) ON DELETE RESTRICT,
    billable        INTEGER NOT NULL CHECK (billable IN (0, 1)),
    request_digest  TEXT    NOT NULL CHECK (length(request_digest) = 64 AND request_digest NOT GLOB '*[^0-9a-f]*'),
    retry_of        TEXT    REFERENCES attempts (id) ON DELETE RESTRICT,
    dispatched_at   TEXT    CHECK (dispatched_at IS NULL OR length(dispatched_at) = 24),
    response_state  TEXT    NOT NULL DEFAULT 'none' CHECK (response_state IN ('none', 'incomplete', 'complete')),
    resolution      TEXT    CHECK (resolution IS NULL OR resolution IN ('send', 'retry', 'abandon')),
    resolved_by     TEXT    CHECK (resolved_by IS NULL OR length(resolved_by) BETWEEN 1 AND 32),
    created_at      TEXT    NOT NULL CHECK (length(created_at) = 24),
    updated_at      TEXT    NOT NULL CHECK (length(updated_at) = 24),
    CHECK (retry_of IS NULL OR retry_of <> attempt_id)
) STRICT;
CREATE INDEX request_journal_retry ON request_journal (retry_of);
