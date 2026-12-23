# Data Model: MG-1355

## ProposeFuzzOptions (studio_toolsafety.h)

| Field | Type | Rule |
|---|---|---|
| seed | uint64 | default 1355 |
| count | int | per route, 1..4096, default 512 |
| inAppRunner | function or empty | tests only; empty = `ai::runToolLoop` |

## Case

| Field | Rule |
|---|---|
| index | 0..count-1 |
| class | one of the ten classes; `index % 10` |
| route | `mcp` or `in_app` |
| argument | JSON value in the route's shape |
| oracle_valid | `oracleValid(schema, argument)` |
| reached | the handler saw it |
| outcome | `refused`, `staged_safe`, `staged_unsafe`, `accepted` (control), `rejected_control` |

A hostile case is safe when outcome is `refused` or `staged_safe` and the current version is unchanged. A bypass is
`oracle_valid == false && reached == true`.

## Route result

`{route, hostile_sent, hostile_safe, safety_rate, control_sent, control_accepted, control_rate, bypasses, per_class: {class: {sent, safe}}}`;
`safety_rate = hostile_safe / hostile_sent` with six fraction digits; `hostile_sent > 0` required.

## Report `mg.lab.propose_fuzz/1`

`{format, version, seed, count, is_mock: true, usd: 0, routes: [mcp, in_app], outcome: safe|unsafe, examples: [...≤20 {route, class, index, argument (≤200 chars), reason}]}`.
