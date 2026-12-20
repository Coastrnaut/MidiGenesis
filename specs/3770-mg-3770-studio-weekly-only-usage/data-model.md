# Data Model: usage.json (MG-3770)

| Field | With a five-hour figure (unchanged) | Weekly-only |
|-------|-------------------------------------|-------------|
| five_hour_percent | number 0..100 | null |
| five_hour_reported | absent | false |
| weekly_percent | number 0..100 | number 0..100 |
| read_at, read_at_utc, source, sends_seen | as today | as today |

Reading back: five_hour_reported false gives a reading without a five-hour figure; a null or missing five_hour_percent
without it is invalid (`factory.usage_unknown`).
