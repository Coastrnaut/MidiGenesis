# Data model: MG-340 Request intent journal

## Migration 0005: `request_journal` (STRICT)

| Column | Type | Constraint |
|---|---|---|
| attempt_id | TEXT PK | REFERENCES attempts (id) ON DELETE RESTRICT |
| billable | INTEGER | IN (0, 1) |
| request_digest | TEXT | length 64, lowercase hex |
| retry_of | TEXT NULL | REFERENCES attempts (id); <> attempt_id; indexed |
| dispatched_at | TEXT NULL | length 24 (UTC) when set |
| response_state | TEXT | IN ('none', 'incomplete', 'complete'), default 'none' (MG-341) |
| resolution | TEXT NULL | IN ('send', 'retry', 'abandon') (MG-341) |
| resolved_by | TEXT NULL | length 1..32 (MG-341) |
| created_at, updated_at | TEXT | length 24 |

## Records

- `JournalEntry { AttemptId attempt; bool billable; std::string requestDigest; std::optional<AttemptId> retryOf;
  std::optional<UtcTime> dispatchedAt; ResponseState responseState; std::optional<Resolution> resolution;
  std::optional<std::string> resolvedBy; UtcTime createdAt, updatedAt; }`
- `BudgetUsage { std::int64_t countedMicros, reservedOpenMicros, knownSpentMicros; std::size_t attempts; }`

## Transitions

attempt: (none) -> intent (recordIntent) -> dispatched (beginDispatch, sets dispatched_at) -> completed | failed
(MG-339) | uncertain (recover). Spend per attempt: intent/dispatched/uncertain -> reserved; completed/failed -> known
cost or reserved; cancelled -> reserved if dispatched_at set, else 0.
