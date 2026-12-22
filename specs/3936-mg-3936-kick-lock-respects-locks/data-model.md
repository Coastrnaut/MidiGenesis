# Data model: MG-3936

`tests/cli/song_writers.tsv`, tab-separated, first line = names of the columns, sorted by file and function:

| Column | Meaning |
|---|---|
| `file` | path under `src/cli` |
| `function` | name of the function that calls a song writer |
| `kind` | `checked`, `new_song`, `unchanged`, `helper` or `not_kept` |
| `reason` | in words; may be empty only for `checked` |

Rules: every writer in the sources is listed once; every line has a writer in the sources; `checked` = a lock check before the first
write in the function.
