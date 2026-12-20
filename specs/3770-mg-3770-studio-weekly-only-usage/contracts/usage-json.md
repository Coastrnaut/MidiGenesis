# Contract: usage.json weekly-only form (MG-3770)

Writer: `writeUsage(run, fiveHour, weekly, now, fiveHourReported = true)` (the studio factory view and `factory usage`).
- fiveHourReported true: `{"five_hour_percent":F,"weekly_percent":W,"read_at":T,"read_at_utc":"...","source":"entered","sends_seen":N}` (unchanged).
- fiveHourReported false: the same with `"five_hour_percent":null` and `"five_hour_reported":false`.

Reader: the runner's typed reading. five_hour_reported false → not reported (weekly stop only); otherwise unchanged.
