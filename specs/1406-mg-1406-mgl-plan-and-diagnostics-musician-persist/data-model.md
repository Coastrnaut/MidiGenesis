# Data Model: MG-1406

## Attempt
| Field | Type | Rule |
|---|---|---|
| seed | integer | seed + i, i = 0..N-1 |
| outcome | string | `kept`, `scored` or `failed` |
| score | number | when scored or kept; 0..1 |
| coverage | number | when scored or kept; above 0 |
| reason | string | when failed; non-empty (`compile refused: <diagnostic>`, `no notes`, `no scorable metric`, `profile unavailable: <message>`) |

## Attempts block (result `attempts`, flow record `attempts`)
| Field | Type | Rule |
|---|---|---|
| requested | integer | N, 2..8 |
| kept_seed | integer | the kept attempt's seed |
| profile | string | the composite profile name |
| profile_note | string | only when the default profile was announced |
| list | array of Attempt | N entries in seed order; exactly one `kept` |

Selection: highest score among non-failed attempts; on exactly equal scores the lowest seed.
