# Data Model: MG-4846

| Command | Files as one set, in order | Always present |
|---|---|---|
| `chart-import` | `--out`, `--report` | `--out` |
| `midi-export` of a chart | `--out`, `--occurrences` | `--out` |
| `recipes compose` | `--out`, `--manifest` | `--out` when a file is written |
| `preview` | `--manifest`, `--out`, `--fit-report` | none |

States of a set after a run: all new (exit 0); all as before (failed write); mixed, only when putting back failed too, and then the message
names each file's state and where the earlier content is kept.
