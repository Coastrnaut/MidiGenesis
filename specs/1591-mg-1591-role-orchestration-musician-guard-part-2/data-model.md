# Data model: MG-1591

- PlannedTask: + `optional` (bool, default false), + `fallback` (string, 1..200 bytes when optional, empty otherwise).
- ReadyReport: + `fallbacks`: list of {task, skipped, fallback} in plan (topological) order.
- BlockedTask: + `reason` (string).
- JSON task object: + `"optional": true` and `"fallback": "..."` only for optional tasks.
