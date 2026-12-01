-- MidiGenesis workspace schema, migration 0004 (MG-491 optional encrypted transcripts). Contract:
-- specs/491-mg-491-optional-encrypted-transcripts/data-model.md. Applied after 0003 inside the same migration
-- transaction. Transcripts are off by default (no transcript_settings row = off). A stored transcript is the redacted
-- request/response text of one MG-490 audit row, protected for the current Windows user before it is written: the
-- ciphertext column never holds plaintext. Deleting a transcript never touches audit rows, attempts or music.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 4;

CREATE TABLE transcript_settings (
    singleton       INTEGER PRIMARY KEY CHECK (singleton = 1),
    enabled         INTEGER NOT NULL CHECK (enabled IN (0, 1)),
    retention_days  INTEGER NOT NULL CHECK (retention_days BETWEEN 1 AND 365),
    updated_at      TEXT    NOT NULL CHECK (length(updated_at) = 24)
) STRICT;

CREATE TABLE provider_transcripts (
    seq                INTEGER PRIMARY KEY,
    audit_seq          INTEGER NOT NULL UNIQUE REFERENCES provider_audit (seq) ON DELETE RESTRICT,
    scheme             TEXT    NOT NULL CHECK (scheme IN ('dpapi-user-v1', 'test-only-v1')),
    ciphertext         BLOB    NOT NULL CHECK (length(ciphertext) BETWEEN 1 AND 2097152),
    ciphertext_sha256  TEXT    NOT NULL CHECK (length(ciphertext_sha256) = 64 AND ciphertext_sha256 NOT GLOB '*[^0-9a-f]*'),
    plaintext_bytes    INTEGER NOT NULL CHECK (plaintext_bytes BETWEEN 0 AND 1048576),
    created_at         TEXT    NOT NULL CHECK (length(created_at) = 24),
    expires_at         TEXT    NOT NULL CHECK (length(expires_at) = 24),
    CHECK (expires_at > created_at)
) STRICT;
CREATE INDEX provider_transcripts_expires ON provider_transcripts (expires_at);
