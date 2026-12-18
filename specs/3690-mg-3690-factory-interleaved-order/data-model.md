# Data model: MG-3690

## Interleave plan `mg.factory.interleave/1` (input file)
| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.factory.interleave/1` |
| order_seed | int | 0..2^63-1 |
| runs | array | 2..16 of `{name, arm, pool, run}`; name `[A-Za-z0-9_-]{1,64}` unique; run unique; paths relative to the plan file |

Unknown or missing fields: `factory.interleave`.

## Order `mg.factory.order/1` (`DIR/order.json`, written once, compared on resume)
| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.factory.order/1` |
| order_seed | int | from the plan |
| plan_sha256 | string | sha256 of the plan file bytes |
| runs | array | `{name, label, pool_sha256}` in plan order |
| positions | array | `{position (1..N), run (name), cell (number)}` |
| order_sha256 | string | sha256 of the canonical JSON `{order_seed, positions}` |

## Interleave pin (in `run.json`)
`interleave: {name, order_seed, order_sha256, positions: [{cell, position}]}`, for this run's cells only.

## Order stamp (in each attempt record of an interleaved run)
`order: {seed, position, order_sha256}`

## Progress (`DIR/progress.tsv`)
One line per handled position: `position<TAB>run<TAB>cell<TAB>state<TAB>code`.
