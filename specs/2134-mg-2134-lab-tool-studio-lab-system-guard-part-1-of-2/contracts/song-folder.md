# Contract: song folder and answer

The song folder and the readings of the text are described once, in `tests/oracles/q1q8/PROTOCOL.md`.

| Command | Exit code |
|---|---|
| `mg_oracle_q1q8 score <song folder>` | 0 scored; 3 song table refused; 4 the implementations differ, no score |
| `mg_oracle_q1q8 planted <work folder>` | 0 every planted song has its expected verdicts in both implementations; 1 otherwise |
| `mg_oracle_q1q8 frozen <source folder>` | 0 text and separation of the sources intact; 1 otherwise |

`score` prints one line per row (`Q5 0 | reason`), then the reports, always including
"Q1 rests on driver receipts and hashes: independence limited", then `Q1-Q8 11110111`.
