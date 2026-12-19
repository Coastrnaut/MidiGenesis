# Data model: MG-1288

No new data. Uses `PlanDraft.defaults` (MG-1982): `tempo`, `metre` (true = nobody chose it; known only while a draft is
made from a brief; not stored) and `planDecides` (MG-1280 amendment 001; false only for the registered-run client).

| defaults.tempo | planDecides | Tempo line |
|----------------|-------------|------------|
| false | any | sent |
| true | true | left out |
| true | false | sent (registered bytes) |

The Metre line follows the same table with `defaults.metre`.
