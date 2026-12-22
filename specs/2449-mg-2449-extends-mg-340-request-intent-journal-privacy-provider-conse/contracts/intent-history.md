# Contract: intent history and role allowance (MG-2449)

## Core (mg::ws, Qt-free, no network)

- `Result<RoleAllowance> roleAllowance(WorkspaceStore&, std::string_view sessionLabel, std::string_view role,
  std::optional<std::int64_t> journalLimitMicros = {})` - read-only. Errors: `ws.budget.label`, `ws.budget.role`,
  `ws.budget.no_session`, `ws.store.*`.
- `Result<Receipt> RequestJournal::recordRecoveredReceipt(const ReceiptInput&)` - same validation as `recordReceipt`;
  only for an attempt in state uncertain, without candidate, not resolved abandon. Errors: `ws.journal.state`,
  `ws.journal.not_found`, `ws.journal.invalid`, `ws.service.read_only`, `ws.envelope.*`, `ws.store.*`. Never sends,
  fetches or retries; recovery never calls it.
- `Result<std::vector<HistoryRow>> RequestJournal::requestHistory(const TaskId&)` - read-only, ordered as FR-006.
  Errors: `ws.journal.not_found` (task), `ws.retry.chain`, `ws.store.*`.
- Refusal messages: `ws.budget.exceeded` from the session budget on a role call appends
  `; clamped by session: <dim> <session left> left (role budget has <role left> left)`; `ws.journal.budget` appends
  `; journal limit: <limit>`. Codes unchanged.

## CLI (studio, read-only rows; exit codes from the R6-061 table)

`studio budget allowance --input <song> --session <label> --role <role> [--journal-limit-micros N] --json`

```json
{"ok": true, "result": {"session": "studio", "role": "arranger", "reason": "session",
  "dimensions": [{"dimension": "cost", "role_remaining": 2000000, "session_remaining": 600000,
                  "journal_remaining": null, "effective": 600000, "reason": "session"}],
  "upper_bound": false, "text": "clamped by the session budget: 0.60 USD left of 5.00 USD (role budget has 2.00 USD left)"}}
```

`studio requests history --input <song> --task <task-id> --json`

```json
{"ok": true, "result": {"task": "tsk_...", "rows": [
  {"attempt": "att_...", "chain": 1, "chain_number": 1, "origin": "first", "recovered": true, "origin_recorded": true,
   "outcome": "committed", "charge_micros": 1200, "mock": true,
   "request": {"digest": "<64 hex>", "billable": true, "dispatched_at": "2026-12-22T10:00:00.000Z"},
   "response": "complete", "candidate": "cnd_...", "edit": {"state": "pending"}}]}}
```

Both rows: no consent needed (nothing is sent), read-only workspace allowed, nothing written.
