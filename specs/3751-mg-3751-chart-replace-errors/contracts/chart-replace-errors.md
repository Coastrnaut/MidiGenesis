# Contract: chart-replace refusals (MG-3751)

| Request | Exit | stderr contains |
|---|---|---|
| has `source` | 2 | `REQ line N: source:` ... `remove it; --base supplies the parent chart` |
| no `source_sha256` | 5 | `[chart.replace.stale] source_sha256: missing` + the parent's SHA-256 |
| wrong `source_sha256` | 5 | `REQ line N: [chart.replace.stale] source_sha256:` + both values |
| changed crossing note | 5 | `REQ line N: [chart.replace.crossing] lanes[I].notes[J]:` ... `send it unchanged` |
| missing crossing note | 5 | `[chart.replace.crossing] lanes[I].notes:` ... `{"start":S,"duration":D,"pitch":P,"velocity":V}` |

`chart-replace --help` adds continuation lines with the fields and an example request.
