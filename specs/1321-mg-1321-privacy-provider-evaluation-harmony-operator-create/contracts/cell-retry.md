# Contract: same-cell retry (MG-1321)

## Library (mg_core, `include/midigenesis/ai/cell_retry.h`)
- `std::string requestContentHash(const StructuredRequest&)` - SHA-256 hex of the canonical request.
- `CellRetryDecision decideCellRetry(const KeyRingLedger&, std::string_view cell, const CellAttempt& last,
  std::int64_t worstMicros, const HasCredential&)` - pure.
- `class CellRetryRunner { CellRetryRunner(KeyRolloverProvider&, KeyRingSession&, PriceTable);
  CellRetryResult send(std::string_view cell, const StructuredRequest&); }` - attempt 1, then at most the bound; returns
  the last response, every attempt entry and the stop code.
- `KeyRingSession::authorizeRetry(label, actor)`, `revokeRetry(label, actor)`,
  `resolveAttempt(cell, attempt, outcome, actor)`, `recordAttempt(CellAttempt)`; actor other than `person` →
  `keyring.not_permitted`. Each persists before returning and is announced as a notice (`retry_authorized`,
  `retry_revoked`, `attempt_resolved`, `retry`, `retry_stop`).

## Studio CLI (person-facing; write rows)
| Command | Flags | Result |
|---------|-------|--------|
| `studio keys retry-authorize <label>` | `--i-authorize` (required), `--ledger`, `--json` | `{label, authorized_at}`; without the flag `studio.usage.params`, nothing recorded |
| `studio keys retry-revoke <label>` | `--i-authorize`, `--ledger`, `--json` | `{label, revoked_at}` |
| `studio keys resolve-attempt` | `--cell`, `--attempt`, `--outcome answered\|not_billed`, `--i-authorize`, `--ledger`, `--json` | `{cell, attempt, resolved}` |
| `studio keys list` (existing) | | gains `retry_authorizations[]` and `cell_attempts[]` (labels, hashes, codes only), absent when empty |

Exit codes as the existing keys rows (0 ok, 2 usage, 7 refused). Nothing is sent by any row.

## Codes
`keyring.retry_not_confirmed`, `keyring.retry_not_authorized`, `keyring.retry_ineligible`, `keyring.retry_bound`,
`keyring.retry_changed`, `keyring.retry_uncertain`, `keyring.retry_cell`, `keyring.not_permitted`; existing codes reused:
`keyring.all_keys_exhausted`, `keyring.unknown_label`, `keyring.log_full`.

## Privacy
No key text, prompt, response or e-mail in any entry, notice or CLI output.
