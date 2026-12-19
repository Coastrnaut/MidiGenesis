# Contract: help and output (MG-3750)

| Call | stdout | stderr | exit |
|---|---|---|---|
| `midigenesis` | general usage | empty | 2 |
| `midigenesis --help` / `-h` | general usage | empty | 0 |
| `midigenesis CMD --help` | usage block of CMD | empty | 0 |
| listed CMD, wrong or missing arguments | empty | `error: wrong or missing arguments for CMD` + block | 2 |
| chart-extract / chart-morph --catalog | indented JSON | empty | 0 |
| chart-write / chart-morph / chart-replace `--out F` | indented JSON, no `source`, `out: F` | empty | 0 |
| the same without `--out` | indented JSON with `source` | empty | 0 |

Listed commands: chart-extract, chart-write, chart-morph, chart-replace, chart, occurrences, midi-export, analyze.
