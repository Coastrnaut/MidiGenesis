# Contract: `mg_evidence entry` for E31 (MG-937)

| command | arguments | exits |
|---|---|---|
| `entry describe --entry E31 [--json] [--test-overrides FILE]` | constants census | 0, 2, 7 |
| `entry step --entry E31 --step briefs --run DIR --root DIR [--test-overrides FILE]` | writes steps/briefs.json, ID-A/B/C.json, base.mgl | 0, 2, 3, 5, 7 |
| `entry analyze --entry E31 --run DIR [--root DIR] [--test-overrides FILE]` | writes albums.json, conformance.json, orders.json, raw.json, result.json | 0, 2, 3, 5, 7 |

Studio calls per brief and seed (unchanged argv, order, count, early stops): arm A `ctx.workspace_import` of the first
song, `auto album --project WS --album-brief ID-A.json --provider offline --seed S`, `auto log --project WS --run R`,
per track branch `export --project WS --branch B --format mid --out DIR --overwrite`, `album links --project WS`; arms
B and C `ctx.workspace_import` of base.mgl, `album create --project WS --file ID-B|C.json`, six `album add-track
--project WS --mgl SONG --id tK`, `album arc --project WS --order-profile classic-v1`, `album relations`, `album
duplicates`, `album links`, per track `export`. No provider other than offline.

Optional keys (strict-reader rule, condition 10): filled at implementation from the emitter source, one row per key read: key | emitter src file:line | omission condition | old default kept. Every key not listed here is required (missing = exit 5, technical-failure record naming key and file).
