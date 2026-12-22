# Data Model: MG-2363

| Entity | Fields | Rules |
|--------|--------|-------|
| exempt (request) | from_bar, to_bar (int 1..100000) or section (string 1..64) | exactly one form; from_bar <= to_bar; section must exist |
| exempted (result) | from_bar, to_bar, section ("" for bars), count | present only when exempt is given |
| Route check | tool, unknownOk, aestheticOk | printed `route <tool>: unknown-value <ok|FAIL>, aesthetic <ok|FAIL>` |
