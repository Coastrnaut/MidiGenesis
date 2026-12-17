# Contract: usage reader (MG-3662)

| Report / situation | Result |
|---|---|
| both lines, values 0..100 | reading (source `claude /usage`) |
| a line missing, or value outside 0..100, or not a number | `cli.usage.reader_failed` "the figures were not found" / "a figure is outside 0..100" |
| program missing | `cli.usage.reader_failed` "Claude Code was not found" |
| no answer within 90 s | `cli.usage.reader_failed` "no answer within 90 seconds" |
| exit code not 0 | `cli.usage.reader_failed` "the usage command failed (exit N)" |
| API-key variable set | `cli.usage.api_key_set` (names only), program not started |

| the log line cannot be written | `cli.usage.log_unwritable` (send refused) |

Every row appends exactly one `mg.cli_usage_reading/1` line. At Send, a failure refuses the send with its code.
