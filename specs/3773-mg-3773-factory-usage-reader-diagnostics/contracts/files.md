# Contract: auto-usage failure evidence (MG-3773)

On `--auto-usage`, a report that exits 0 but cannot be read:
- `<log folder>/usage-raw-<at>.txt`: masked text (`[email]`, `[token]`), at most 64 KiB plus a cut note.
- `<log folder>/usage-log.jsonl`: `{"schema":"mg.cli_usage_reading/1","at":T,"ok":false,"code":"cli.usage.reader_failed","reason":"...","source":"claude /usage","raw_file":"usage-raw-<at>.txt"}`.
- One more try after 3 seconds; its own log line (and its own raw file if it fails the same way).
- Both fail: the run pauses, `factory.usage_unknown`, message ending "... its text is kept in usage-raw-<at>.txt".
- Reads on one machine take turns (lock file in the temporary folder).
