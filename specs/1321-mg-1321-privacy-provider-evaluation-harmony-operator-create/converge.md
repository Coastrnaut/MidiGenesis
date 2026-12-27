# Outside converge: MG-1321

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps** (16: not implemented)

Nothing of this feature exists at 8d6b3e0d23. The files the plan and tasks name are absent: include/midigenesis/ai/cell_retry.h,
src/ai/keys/cell_retry.cpp, tests/core_standalone/cell_retry_check.cpp. No source or test contains `CellRetryRunner`, `authorizeRetry`,
`retry_authorizations`, `cell_attempts`, `retry-authorize`, `keyring.retry_changed`, `keyring.retry_bound` or `keyring.retry_uncertain`.
No test named `*cap_0035*` is registered (ctest-8d6b-names.tsv). All 15 tasks are unticked, which matches the code.

| Item | (a) caller from a product entry point | (b) registered gate test | (c) promise text | Verdict |
|---|---|---|---|---|
| FR-001 confirmed credit rejection distinguished | missing | none (backlog.cap_0035.ac01_confirmed_credit_rejection_same_cell not registered) | - | gap: missing |
| FR-002 retry only on announced, authorized, eligible key | missing | none | - | gap: missing (money) |
| FR-003 byte-identical retry, `keyring.retry_changed` | missing | none | - | gap: missing (money) |
| FR-004 attempt bound, `keyring.retry_bound` | missing | none | - | gap: missing (money) |
| FR-005 one ledger entry per attempt | missing | none | - | gap: missing (lost-work record) |
| FR-006 uncertain never retried, replay refused | missing | none | - | gap: missing |
| FR-007 rate limit never retries | missing (no retry exists at all) | none | - | gap: missing (no test) |
| FR-008 person-only authorize/revoke via studio keys CLI | missing (no `keys retry-authorize` row) | none (cli.cap_0035_keys_retry not registered) | - | gap: missing |
| FR-009 old ledgers unchanged | trivially true (no new fields) | existing key-ring tests pass | - | gap: unproven (no test of the new reader) |
| FR-010 labels/hashes only, zero outbound | missing | none | - | gap: missing |
| FR-011 every retry/stop announced | missing | none | - | gap: missing |
| SC-001..SC-005 | missing | none | - | gap: missing (5) |

Gaps: 16 (FR-001..FR-011, SC-001..SC-005). Money (medium): no unsafe resend exists, because no retry exists; the promised same-cell retry
after a confirmed credit rejection, with its bound and its identical-bytes check, is absent, so this id delivers nothing yet.
