# Data model: MG-2449

## Stored (migration 0012, next free number)

| Table.column | Type | Rule |
|---|---|---|
| `request_journal.receipt_route` | TEXT NULL | `dispatched` (recordReceipt), `recovered` (recordRecoveredReceipt); NULL = written before this feature or no receipt |

`JournalEntry.receiptRoute`: `std::optional<ReceiptRoute>`; MemoryWorkspaceStore and SqliteWorkspaceStore keep it.

## Role allowance (read-only)

| Field | Meaning |
|---|---|
| `role`, `sessionLabel` | inputs |
| `dimensions[]` | requests, input_tokens, output_tokens, cost: `roleRemaining`, `sessionRemaining`, `journalRemaining` (cost only, when a limit is passed), each optional (absent = unlimited); `effective` (min of present, absent = unlimited); `reason` |
| `reason` (headline) | first clamped dimension's reason in the order above, else `none` |
| `upperBound` | a cost remainder with a counted unknown cost |
| `text` | one plain sentence when clamped, empty otherwise |

Reason per dimension: `no_role_budget` (role has no role budget; effective = session), `session` (session remainder <
role remainder), `journal_limit` (journal remainder smallest), `none` (role remainder smallest or all unlimited).
Ties: the role binds (`none`).

## Answer origin

`first` | `retry` (chainNumber 2.., retryOf) plus `recovered: bool`; `originRecorded: false` with origin
`not_recorded` when `receipt_route` is NULL for an attempt that has a candidate (old route; `retry` is still derived
from `retry_of`).

## History row

| Field | Source |
|---|---|
| `attempt`, `chain`, `chainNumber` | attempts + `retry_of` |
| `origin`, `recovered`, `originRecorded` | above |
| `outcome` | MG-341 `classifyOutcome` name |
| `chargeMicros` | `countedMicros` or the linked ledger row's charge |
| `mock` | profile id test (research R7) |
| `request` | digest, billable, dispatchedAt |
| `response` | none / incomplete / complete |
| `candidate` | id or none |
| `edit` | none / pending / applied (decision, version) / rejected (decision) / not_applied (stale, superseded) / unknown |

## State changes (recovered route)

attempt `uncertain -> completed`; task `uncertain -> waiting_approval` (system reconcile) or untouched with
`task_lifecycle: no_legal_move` as recordReceipt does; proposal `pending`; event `candidate.recovered`. Refused with
`ws.journal.state` when the attempt is not uncertain, has a candidate or is resolved `abandon`.
