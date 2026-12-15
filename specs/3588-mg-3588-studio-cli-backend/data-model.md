# Data model: MG-3588

- **CliRouteSettings** (studio settings): `backend` (`claude_code_cli` | other), `model`, `effort`, `pauseLimitPercent`
  (1..95, default 95, confirmed in owner decision 91; values above 95 refused `cli.settings.pause_limit`), `personalCallCap` (none by default, or >= 1),
  `personalCallsStarted` (>= 0), `proofRun` (`none` default | `D` | `B` | `E` | `C`), `sizeLimitBytes` (1..400000, default 400000).
- **CliConsent** (per project): `cliVersion`, `model`, `acceptedAt` (ISO time), `wordingSha256`, `withdrawn` (bool).
- **UsageReading**: `fiveHourPercent` (0..100), `weeklyPercent` (0..100), `readAt`, `source` (`entered` | reader name).
  Valid when `now - readAt <= 600 s` and `readAt` is later than the start of the last send; checked at Send and again
  right before launch.
- **ProofBudgetRow** (append-only `proof-budget.jsonl` in the per-user studio data folder): `proof`, `projectId`,
  `callNumber`, `startedAt`. Shares: D 4, B 6, E 4, C 10 (total 24). Written before the program starts; never edited,
  removed or reset; fake-program sends never write.
- **GuardDecision**: `allow` | refusal code (`consent.required`, `cli.api_key_source`, `cli.flag_forbidden`,
  `cli.request_too_large`, `cli.proof.budget_unknown`, `cli.proof.budget_spent`, `cli.calls.cap`, `cli.usage.unknown`, `cli.usage.weekly_stop`, `cli.usage.five_hour_pause`).
- **CliCallRecord** (project provider audit): `schema` `mg.studio_cli_call/1`, `callNumber`, `projectId`, `cliVersion`,
  `flags[]`, `authMode`, `model`, `effort`, `usage` (UsageReading), `outboundSha256`, `replySha256`, `runEnd`,
  `failureCode`, `mock`.

State: `idle → previewed → sending → (done | failed | cancelled)`; a refusal returns to `idle`; `weekly_stop` sets a
session stop that only a new reading below 79% clears.
