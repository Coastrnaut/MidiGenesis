# Data Model: MG-4708

- **SharedBudget::Ticket**: `id`, `tokens` (reserved total), `holder`, new `outputLimit` (the output part reserved: the request's limit or the worst case).
- **SharedBudgetUsage**: existing fields plus `overreportedTokens` (≥ 0; reported output above `outputLimit`, already
  included in `tokens`, which is charged uncapped).
- **SharedBudgetProvider**: new optional constructor argument `fingerprintMax` (model output maximum; absent = unknown).
- **Batch job report**: `candidateRecordHash` now set for every conflict kind (`overlap`, `context_stale`, `merged_draft`).
- **Worst-case output**: `max(modelMax, 0)` when the fingerprint reports one, else 128000; used when `maxTokens <= 0`;
  otherwise `maxTokens`.
