# Data model (MG-5423)

No stored format changes.

| Thing | Values | Meaning for a rerun |
|---|---|---|
| `UsageLimit::answers` | 0 | sent again without a yes |
| | 1 or more | needs a yes; the message gives the number |
| | -1 | needs a yes; the message says that it can't be read |
| `UsageLimit::files` | names in the folder of the try | named in the message |
| `RunOptions::acceptUncertain` | true | the person's yes to a possible second payment (MG-4409 and MG-5423) |

New line in `events.log`: see [contracts/rerun-refusal.md](contracts/rerun-refusal.md).
