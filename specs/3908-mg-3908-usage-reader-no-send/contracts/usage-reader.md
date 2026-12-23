# Contract: usage reader (MG-3908)

- Argv after any stand-in prefix: exactly `-p`, `/usage`. Never `--bare`; no other argument.
- Output classification: figures read -> reading; no "Current week (all models):" line, non-blank, no label line
  (research R1) -> `cli.usage.reader_model_reply_suspected`; everything else unreadable, empty, non-zero exit, time-out,
  not started -> `cli.usage.reader_failed`.
- Usage log: `auth_mode`, `at_utc` (UTC, `YYYY-MM-DDTHH:MM:SSZ`) and `exit_code` (null when not started or not ended
  normally) on every line; a usage read is never a cell, attempt or send; `possible_send: true` on a suspected reply; masked raw text kept in the factory.
- Factory: suspected reply -> one start, pause `factory.usage_unknown` with the note "Claude Code answered the usage
  command with text that looks like a model reply, so the command may have been sent to the model as a prompt (counted
  as a possible send in usage-log.jsonl); it was not tried again and nothing else was sent"; reader_failed -> retries
  3 s, 30 s, 60 s.
