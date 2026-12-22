# Contract: reproduce outcome (MG-3925)

| Compared entries | Differences | Outcome | Exit (no --track) | Exit (--track) |
|---|---|---|---|---|
| 0 | none | nothing_compared (+ outcome_reason) | 5 | 5 |
| 0 | some | differs | 5 | the track verdict |
| >= 1 | none | reproduced | 0 | the track verdict |
| >= 1 | some | differs | 5 | the track verdict |

wrong_build is unchanged. The schema is tools/evidence/record-schemas.json evidence-reproduce.schema.json.
