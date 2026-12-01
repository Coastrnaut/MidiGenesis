# Data model: MG-491 Optional encrypted transcripts

Migration `0004_provider_transcripts.sql` (user_version 4).

## transcript_settings (at most one row; absent = off)

| Column | Type / bound |
|---|---|
| singleton | INTEGER PRIMARY KEY CHECK (= 1) |
| enabled | 0/1 |
| retention_days | INTEGER 1..365 |
| updated_at | UTC 24 |

## provider_transcripts

| Column | Type / bound | Notes |
|---|---|---|
| seq | INTEGER PRIMARY KEY | |
| audit_seq | INTEGER NOT NULL UNIQUE -> provider_audit.seq | one transcript per audit row |
| scheme | TEXT IN ('dpapi-user-v1', 'test-only-v1') | protection scheme label |
| ciphertext | BLOB, 1..2097152 bytes | never plaintext |
| ciphertext_sha256 | TEXT 64 hex | integrity before decrypting |
| plaintext_bytes | INTEGER 0..1048576 | |
| created_at, expires_at | UTC 24 | expires_at > created_at |

Plaintext format inside the ciphertext: `MGTX1\n` + JSON `{"request": <redacted>, "response": <redacted>}`.
