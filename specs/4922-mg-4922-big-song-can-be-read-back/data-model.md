# Data Model: MG-4922

No stored format changes.

| Item | Limit | Before | Now |
|---|---|---|---|
| stored text (version, plan, wishes) | bytes | 64 MiB | 64 MiB |
| | values on reading | 10,000,000 | 33,554,433 (cannot be reached) |
| project file | bytes on reading | 256 MiB | 256 MiB |
| | bytes on writing | none | 256 MiB, refused with `project.too_large` |
| | values on reading | 12,000,000 | 38,347,923 (cannot be reached by a written file) |
| kept edit | bytes on writing | none | 256 MiB, refused with `ws.kept.write` |
| | values on reading | 12,000,000 | 134,217,729 (cannot be reached) |
| kept candidate, note change | bytes on writing, values on reading | 64 MiB; 10,000,000 values | 64 MiB; values that fit into it |
| journal state | bytes on writing | none | 256 MiB, refused with `journal.too_large` |
| | bytes and values on reading | 64 MiB, 10,000,000 | 256 MiB, 134,217,729 |
| journal file | bytes | MG-4496: cut down to two states above 64 MiB | the same |
