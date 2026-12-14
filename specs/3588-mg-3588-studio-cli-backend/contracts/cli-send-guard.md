# Contract: CLI send guard (Qt-free)

`GuardDecision decideSend(const SendFacts&)` where SendFacts holds: consent (present, version, model), API-key variable
names found, argument list, user-text bytes, settings, reading (optional), now, session stop flag.

| Case | Input | Decision |
|---|---|---|
| no consent / other version or model | consent missing or mismatched | `consent.required` |
| API-key variable set | names non-empty | `cli.api_key_source` |
| `--bare` in args | args contain `--bare` | `cli.flag_forbidden` |
| too large | bytes > sizeLimit | `cli.request_too_large` |
| cap | callsStarted >= callCap | `cli.calls.cap` |
| no reading / stale (> 600 s) | | `cli.usage.unknown` |
| weekly >= 79.0 | | `cli.usage.weekly_stop` (sets session stop) |
| five-hour >= pauseLimit | | `cli.usage.five_hour_pause` |
| otherwise | | `allow` |

Order is the table order. A refusal never increments `callsStarted`; a started attempt always does.
