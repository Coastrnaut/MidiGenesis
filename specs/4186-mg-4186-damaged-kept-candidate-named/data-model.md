# Data model: MG-4186

## DamagedCandidate (not stored)
| field | type | rule |
|---|---|---|
| number | int >= 1 | position among the branch's kept records (R2) |
| id | string | the candidate id named by the kept event |
| code | string | ws.blob.* / ws.store.* , candidate.record, candidate.altered, or the restore's code |
| reason | string | fixed words for the code (R5); never record bytes |

Found again on every reading; a later readable copy of the same id replaces it (edge case "kept again").
