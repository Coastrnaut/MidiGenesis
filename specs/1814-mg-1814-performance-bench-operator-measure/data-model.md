# Data Model: edit_latency block

| Field | Type | Rule |
|---|---|---|
| project | object | bars 128, tracks 8, notes (int >= 0) |
| completion | timing + what, statistic "median_ms", budget_ms 20000, within_budget | MG-719 timing record |
| edit | timing + p50_ms, p90_ms, p95_ms, p99_ms, edits, statistic "p95_ms", budget_ms 250, within_budget | edits = 20 x iterations |
| first_playable | timing + statistic "median_ms", budget_ms 5000, within_budget | compile + SMF bytes |
| rule | string | the three numbers are separate; none is a sum of the others |
| budget_note | string | budgets are stated uncalibrated targets; within_budget is a reading, not a pass or fail |

within_budget = ok AND value(statistic) <= budget_ms. A failed entry has ok false, error, within_budget false and is
listed as `edit_latency/<entry>` in failed_stages.
