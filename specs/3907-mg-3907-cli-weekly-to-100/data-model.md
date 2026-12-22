# Data model: MG-3907

No new data. Changed meaning only:

- **UsageReading.weeklyPercent** (0..100, unchanged validation): a value at or above **100** now triggers the weekly
  stop (was 79).
- **SendFacts.sessionStopped / GuardDecision.setsSessionStop / clearsSessionStop**: unchanged shape; set by a 100%
  reading, cleared by a valid reading below 100%.
- **Factory UsageCheck**: `stopped` / `cli.usage.weekly_stop` / exit code 5 when weekly >= 100.
- **Run folder** (parallel test): `plan.json`, consent, `cells/NNN/attempt-K/record.json` (fields used: `title`,
  `cell`, `request_sha256`, `state`, `route_actual`), `usage-log.jsonl`, `status.json`.
