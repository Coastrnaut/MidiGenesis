# Data model: MG-490 Audit persistence

Migration `0003_provider_audit.sql` (user_version 3).

## provider_audit (append-only)

| Column | Type / bound | Notes |
|---|---|---|
| seq | INTEGER PRIMARY KEY | creation order |
| attempt_id | -> provider_attempts.id, NULL | MG-485 attempt when budgeted |
| session_label | TEXT 1..64 bytes | |
| role | TEXT 1..32 | |
| provider_profile | TEXT 1..64 | opaque profile id |
| provider_name | TEXT 1..64 | adapter name label |
| provider_kind | TEXT 1..32 | offline, claude, local_compatible, ... |
| mock | 0/1 | |
| model | TEXT <= 128 bytes | |
| request_id | TEXT <= 128 | redacted |
| schema_hash, request_hash | TEXT 64 hex | |
| response_hash | TEXT 64 hex or NULL | NULL unless completed |
| tools | TEXT <= 4000 | JSON array of tool names `[A-Za-z0-9_-]{1,64}`, at most 64 |
| stop_reason | TEXT <= 32 | |
| outcome | completed, failed, refused | |
| failure_kind | TEXT <= 32 | |
| failure_code | TEXT <= 64 | |
| http_status | INTEGER 0..999 | |
| usage_known | 0/1 | tokens NULL unless 1 |
| input_tokens, output_tokens | INTEGER >= 0 | |
| result_hash | -> blobs.hash, NULL | the exact musical result |
| candidate_id | -> candidates.id, NULL | |
| revision_id | -> revisions.id, NULL | |
| created_at | UTC 24 | |
| linked_at | UTC 24 or NULL | set with the link |

Checks: response_hash present iff outcome = completed; linked_at present iff result_hash present; candidate/revision
require result_hash.
