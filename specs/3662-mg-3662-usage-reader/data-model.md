# Data model: MG-3662

- **UsageReading** (MG-3588): fiveHourPercent 0..100, weeklyPercent 0..100, readAt (epoch s), source "claude /usage".
- **Reader failure**: code `cli.usage.reader_failed` | `cli.usage.api_key_set`, message (plain reason).
- **Log line** `mg.cli_usage_reading/1`: `{schema, at, ok, five_hour_percent?, weekly_percent?, code?, reason?, source,
  delivered?}`; `api_key_variables` names only when refused for that.
