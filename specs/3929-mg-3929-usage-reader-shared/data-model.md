# Data Model: MG-3929 shared usage reading

File `midigenesis-claude-usage-shared.json` beside the turn lock (schema `mg.cli_usage_shared/1`):
`{schema, login_sha256, reading?: {read_at, weekly_percent, five_hour_reported, five_hour_percent|null, source,
limit_reached, status?}, failed_at?, failure_reason?}`.

- `login_sha256`: sha256 of "claude-config:" + the CLAUDE_CONFIG_DIR given to Claude Code, or "claude-config:default".
- `reading` is used at `now` when: source is "claude /usage" or "claude stream rate_limit_event"; 0 <= now - read_at <= 300
  (read_at at most 60 s in the future); weekly 0..100; five-hour 0..100 when reported.
- `failed_at` (a report without figures) holds every run of the login from a new read while 0 <= now - failed_at <= 60.
- Anything else (unparsable, another schema or login) is ignored.
- Merge: the newest `read_at` counts, also when lower; at the same `read_at` the higher weekly figure counts.

Reply event (Claude Code stream line, undocumented): `type` "rate_limit_event", `rate_limit_info.unifiedWindows.seven_day`
{`utilization` 0..1, `status`, `resetsAt`}, line `written_at` (UTC). No five-hour window: five-hour not reported.

Usage-log line for a shared use: the usual fields plus `shared: true`, `source`, `source_read_at`. A reply event's line
adds `from_reply: true` and `source_documented: false`. Record budget: `usage_source` "shared-<source>" for a shared
reading, `usage_shared: true`, `usage_after_source`.
