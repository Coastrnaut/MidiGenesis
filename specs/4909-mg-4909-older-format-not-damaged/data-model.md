# Data model: MG-4909

Nothing is stored. Values in memory and in the answer:

| Name | Fields | Rules |
|---|---|---|
| Older format | `schema` (1 to the program's format minus 1), `problems` (text lines) | no problems: no damage found; only for a file opened for an integrity check |
| Health facts and report | `olderSchema` (0: not older) | adds the issue `ws.health.older_format` when the integrity is ok; never stops saving |
| `olderFormat` in `--json` | `schema`, `current`, `message` | present only for a healthy song of an older format; `message` holds the older-format text and what was not checked |
