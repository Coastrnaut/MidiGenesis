# Data model: MG-1078

## AuthorizationRecord (`mg.auth/1`)
| Field | Type | Rule |
|-------|------|------|
| schema | string | exactly `mg.auth/1` |
| authorization_id | string | 1..64 of `[A-Za-z0-9_-]` |
| mode | string | `paid` or `local_model` |
| provider | string | `claude` (mode paid) or `local` (mode local_model) |
| model | string | 1..128 printable ASCII, exact id |
| share | string | `research`/`engineering` for paid, `none` for local_model |
| cap_usd | string | decimal, <= 6 fraction digits; > 0 for paid, `0` for local_model; parsed to micro-USD |
| commands | array of string | non-empty, each one of fullsong, bench, aisong, production, resume, resolve, connect; no duplicates |
| not_before_utc, not_after_utc | string | `YYYY-MM-DDTHH:MM:SS[.mmm]Z`, not_before < not_after |
| approved_by | string | 1..64 characters |
| approval_quote | string | 1..2000 characters |
| approved_utc | string | timestamp form as above |

File: <= 64 KiB, valid UTF-8, one JSON object, no duplicate keys.

## AuthorizationRequest (what the run wants)
command, mode, provider, model, share, requested cap (micro-USD or none).

## AuthorizationVerdict
`accepted` | code (`auth.*`) + field + message; plus `authorization_id` and `sha256` of the file bytes when parsed.

## TransportSpyCounts
chain_builds, adapter_sends, transport_attempts, host_lookups, network_objects (all uint64, per run).

## State
Record file -> parsed (or `auth.malformed`/`unknown_field`/`missing_field`) -> checked against request and clock
(`mismatch`/`expired`/`not_yet_valid`/`over_share`) -> accepted -> run proceeds with effective cap.
