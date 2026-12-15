# Contract: CLI send guard (Qt-free)

`GuardDecision decideSend(const SendFacts&)` where SendFacts holds: consent (present, version, model), API-key variable
names found, argument list, user-text bytes, settings, reading (optional), last send start time, proof budget rows
(or unreadable), now, session stop flag. Called at Send and again immediately before launch.

| Case | Input | Decision |
|---|---|---|
| no consent / other version or model | consent missing or mismatched | `consent.required` |
| API-key variable set | names non-empty | `cli.api_key_source` |
| `--bare` in args | args contain `--bare` | `cli.flag_forbidden` |
| too large | bytes > sizeLimit | `cli.request_too_large` |
| proof budget unreadable | proofRun != none and record missing or unreadable | `cli.proof.budget_unknown` |
| proof share spent | rows for proofRun >= share (D 4, B 6, E 4, C 10) | `cli.proof.budget_spent` |
| personal cap | cap set and personalCallsStarted >= cap | `cli.calls.cap` |
| no reading / stale (> 600 s) / taken before last send start | | `cli.usage.unknown` |
| weekly >= 79.0 | | `cli.usage.weekly_stop` (sets session stop) |
| five-hour >= pauseLimit | | `cli.usage.five_hour_pause` |
| otherwise | | `allow` |

Order is the table order. A refusal never increments a counter or writes a budget row; a started attempt always does
(the proof row is written before the start). Fake-program sends never write proof rows.
