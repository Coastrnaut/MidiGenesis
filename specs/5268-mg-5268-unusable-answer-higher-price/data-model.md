# Data model: MG-5268

No stored format changes.

| Thing | Fields | Rules |
|---|---|---|
| Worst case of an answer (in memory) | tokens in, tokens out, cost, `model` whose price it is, `higher`, `priceUnknown` | never below the reservation; at most one of the two marks |
| Attempt in the session or batch | as before | `cost.reason` can carry the words of [contracts/worst-case.md](contracts/worst-case.md) |
| Attempt in the song project | as before | its use can be above its reservation although its tokens aren't |
| Request's own cost record | as before | its price list is that of the model whose price counts |
