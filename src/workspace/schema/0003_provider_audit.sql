-- MidiGenesis workspace schema, migration 0003 (MG-490 audit persistence). Contract:
-- specs/490-mg-490-audit-persistence/data-model.md. Applied after 0002 inside the same migration transaction.
-- One append-only row per provider exchange: provider and model identity, request/response fingerprints, tool names,
-- usage, outcome and a one-time link to the exact musical result (content-addressed blob, optional candidate and
-- revision). No transcript: never prompts, responses, tool arguments, credentials, account e-mail or personal paths.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 3;

CREATE TABLE provider_audit (
    seq               INTEGER PRIMARY KEY,
    attempt_id        TEXT    REFERENCES provider_attempts (id) ON DELETE RESTRICT,
    session_label     TEXT    NOT NULL CHECK (length(CAST(session_label AS BLOB)) BETWEEN 1 AND 64),
    role              TEXT    NOT NULL CHECK (length(role) BETWEEN 1 AND 32),
    provider_profile  TEXT    NOT NULL CHECK (length(provider_profile) BETWEEN 1 AND 64),
    provider_name     TEXT    NOT NULL CHECK (length(CAST(provider_name AS BLOB)) BETWEEN 1 AND 64),
    provider_kind     TEXT    NOT NULL CHECK (length(provider_kind) BETWEEN 1 AND 32),
    mock              INTEGER NOT NULL CHECK (mock IN (0, 1)),
    model             TEXT    NOT NULL CHECK (length(CAST(model AS BLOB)) <= 128),
    request_id        TEXT    NOT NULL CHECK (length(CAST(request_id AS BLOB)) <= 128),
    schema_hash       TEXT    NOT NULL CHECK (length(schema_hash) = 64 AND schema_hash NOT GLOB '*[^0-9a-f]*'),
    request_hash      TEXT    NOT NULL CHECK (length(request_hash) = 64 AND request_hash NOT GLOB '*[^0-9a-f]*'),
    response_hash     TEXT    CHECK (response_hash IS NULL OR (length(response_hash) = 64 AND response_hash NOT GLOB '*[^0-9a-f]*')),
    tools             TEXT    NOT NULL CHECK (length(CAST(tools AS BLOB)) <= 4000),
    stop_reason       TEXT    NOT NULL CHECK (length(stop_reason) <= 32),
    outcome           TEXT    NOT NULL CHECK (outcome IN ('completed', 'failed', 'refused')),
    failure_kind      TEXT    NOT NULL CHECK (length(failure_kind) <= 32),
    failure_code      TEXT    NOT NULL CHECK (length(failure_code) <= 64),
    http_status       INTEGER NOT NULL CHECK (http_status BETWEEN 0 AND 999),
    usage_known       INTEGER NOT NULL CHECK (usage_known IN (0, 1)),
    input_tokens      INTEGER CHECK (input_tokens >= 0),
    output_tokens     INTEGER CHECK (output_tokens >= 0),
    result_hash       TEXT    REFERENCES blobs (hash) ON DELETE RESTRICT,
    candidate_id      TEXT    REFERENCES candidates (id) ON DELETE RESTRICT,
    revision_id       TEXT    REFERENCES revisions (id) ON DELETE RESTRICT,
    created_at        TEXT    NOT NULL CHECK (length(created_at) = 24),
    linked_at         TEXT    CHECK (linked_at IS NULL OR length(linked_at) = 24),
    CHECK ((outcome = 'completed') = (response_hash IS NOT NULL)),
    CHECK ((linked_at IS NULL) = (result_hash IS NULL)),
    CHECK (result_hash IS NOT NULL OR (candidate_id IS NULL AND revision_id IS NULL)),
    CHECK (usage_known = 1 OR (input_tokens IS NULL AND output_tokens IS NULL))
) STRICT;
CREATE INDEX provider_audit_attempt ON provider_audit (attempt_id);
CREATE INDEX provider_audit_session ON provider_audit (session_label);
CREATE INDEX provider_audit_result ON provider_audit (result_hash);
CREATE INDEX provider_audit_candidate ON provider_audit (candidate_id);
CREATE INDEX provider_audit_revision ON provider_audit (revision_id);
