# Contract: exit codes of the listed commands (MG-3749)

Usage line added to `midigenesis` (no arguments):
`exit codes: 0 ok, 2 bad argument (unknown option, value or name), 3 file not readable or writable, 4 input not understood, 5 refused by a rule, 6 export or write failed, 7 unknown (chart check)`

| Situation | Code |
|---|---|
| `--nosuch` on chart-extract, chart-write, chart-morph, chart-replace, chart, occurrences, analyze | 2 |
| `chart-extract`/`chart-morph --lane NOPE` | 2, message lists lane codes |
| `analyze FILE --weights nosuch` | 2, message names `nosuch` |
| `chart-extract` straddle without `--boundary-policy preserve` | 5 `[chart.extract.straddle]` |
