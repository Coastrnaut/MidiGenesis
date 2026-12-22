# Data Model: shared usage reading

File `midigenesis-claude-usage-shared.json` (schema `mg.cli_usage_shared/1`):
`{schema, login_sha256, read_at, five_hour_percent|null, five_hour_reported, weekly_percent}`.
Valid at `now` when: schema matches; login_sha256 equals this run's; 0 <= now - read_at <= 120; weekly 0..100; five-hour
0..100 when reported. Anything else (unparsable, missing field) is ignored.
Usage-log line for a shared use: the usual fields plus `shared: true` and `source_read_at` (and its UTC text).
