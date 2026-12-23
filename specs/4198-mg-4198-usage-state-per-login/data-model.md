# Data model: Usage state per login

## Login state file
- Name: `midigenesis-claude-usage-state-v4-<k16>.json`, k16 = first 16 hex digits of the login key
  (sha256 of "claude-config:" + settings folder, or "default" with no folder).
- Content: unchanged `mg.cli_usage_shared/3` record (login_sha256, reading, failed_reads, failed_reads_at_success,
  failed_at, failure_reason, extra_usage_at, start_seq, open start record, next_read_due, folder stop).
- States: missing (no state yet) | readable (used and written) | unreadable (exists, cannot be read as this login's
  record after 2 s: reads refused, never written).

## Previous shared file
- Name: `midigenesis-claude-usage-shared-v3.json`; read only.
- Classes: names this login (taken over when the login has no own file) | names another login (ignored for this
  login) | unreadable or no login (reads of a login with no own file are refused).

## Refusal
- Code `cli.usage.state_unreadable`; message: "the usage state file <path> cannot be read as this login's usage state
  (<why>), so no usage read was started and nothing is sent. A person can check the file and then repair or remove it;
  the program never changes it."
