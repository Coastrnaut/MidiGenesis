# Data model: MG-4933

MissingPart (MG-4432), two new fields:

| Field | Rule |
|-------|------|
| clashWith | track name of the other part; "" when it isn't a planned range or there is no stale conflict |
| clashBars | shared 1-based bars, ascending; empty unless the code is `context_stale` |
