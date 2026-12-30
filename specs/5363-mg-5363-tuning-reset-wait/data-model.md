# Data model: MG-5363

No stored data and no new field. The function works with what it has:

| Name | Meaning |
|---|---|
| `n` | the note without a channel for its bend |
| `resetAt` | when the key's tuning is restored: the end of the chain of the part's overlapping notes on that key, at least `n`'s end |
| `otherParts` | key, start and end of every note of the other parts |
| `holding` | the part's notes that have a bend or were tuned by key before |
| `SmfExportReport::tuningGaps` | per part: notes without a channel, tuned by key, not kept (unchanged) |
