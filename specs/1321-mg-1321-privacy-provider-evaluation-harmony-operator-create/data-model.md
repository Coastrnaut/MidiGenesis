# Data model: MG-1321

Both arrays are optional members of `mg.keyring_ledger/1`, written only when not empty (a ledger without them is read
with empty arrays and saved with the same bytes).

## RetryAuthorization (`retry_authorizations[]`)
| Field | Type | Rule |
|-------|------|------|
| label | string | a live key label of the ring (`keyring.unknown_label`) |
| authorized_at | UTC text | session clock |
| revoked_at | UTC text | absent while active |
| by | `person` | only value accepted (`keyring.not_permitted`) |

## CellAttempt (`cell_attempts[]`)
| Field | Type | Rule |
|-------|------|------|
| cell | string | 1..128 chars `A-Za-z0-9._:-`, opaque (`keyring.retry_cell`) |
| attempt | integer | 1.., consecutive per cell |
| key | string | label used |
| request_sha256 | 64 hex | equal for every attempt of the cell (`keyring.retry_changed`) |
| outcome | `answered` \| `credit_rejected` \| `refused` \| `uncertain` \| `cancelled` | |
| code | string | failure code, empty when answered |
| at | UTC text | |
| mock | bool | true for a mock provider |
| resolved | {outcome: answered\|not_billed, at, by: person} | only on uncertain attempts, set once |

Cap: 10,000 attempts (kMaxRolloverRecords); full → `keyring.log_full`, nothing sent.

## Decision (`decideCellRetry`)
Inputs: ledger snapshot, cell id, last attempt, worst micros, HasCredential. Output: `Retry{key}` or
`Stop{code}` with code in `keyring.retry_not_confirmed` (not a confirmed credit rejection: the caller gets the failure),
`keyring.retry_not_authorized`, `keyring.retry_ineligible`, `keyring.retry_bound`, `keyring.all_keys_exhausted`.
Before attempt 1: `keyring.retry_uncertain` when the cell has an unresolved `uncertain` or `cancelled` attempt;
`resolved` may be set on either.
