# Data model: MG-469 Progress map

Derived read models only.

- **ProgressStatus**: `NotStarted | Queued | Running | Draft | Approved | Blocked` (words: not started, queued, running, draft, approved, blocked).
- **TaskProgress**: `status` (optional; empty for cancelled), `reason`.
- **ProgressCellTask**: `key`, `role`, `taskId`, `status`, `reason`.
- **ProgressCell**: `status`, `counts[6]`, `tasks` (queue order), `text()` = "<word> (<n> <word>, ...)" in precedence order or "not started".
- **ProgressRow**: `trackId` (0 for missing), `name`, `missing`.
- **ProgressColumn**: `label`, `fromBar`, `toBar` (1-based inclusive), `outside`.
- **ProgressMap**: `session`, `rows`, `columns`, `cells` (row-major), `tasks`, `cancelled`; `cellLabel(r, c)`, `text()`.

Rules: coverage = region overlap (whole song covers all columns) and track scope (empty = every song track, never
missing rows); precedence blocked > running > draft > queued > approved.
