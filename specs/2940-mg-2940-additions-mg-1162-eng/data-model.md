# Data Model: MG-2940

## Leg input v2 (`mg.reproduce_leg_input/2`)

Every version-1 field, plus:

| field | type | rule |
|---|---|---|
| engine_version | string | required, non-empty |
| model_version | string | required, non-empty; `none` when no model |
| regeneration_seed | string or integer | required |
| not_run_reason | string | required and non-empty when `ran` is false |

## Leg record v2 (`mg.reproduce_leg/2`)

Every version-1 field (schema value `mg.reproduce_leg/2`), plus `engine_version`, `model_version`,
`regeneration_seed` (string), `tolerance` (string), `render_kind` (`reproducible render` | `fresh take` | `missing`),
`explanation` (string), and `not_run_reason` (string, only when the origin is `not_run`).

## Protocol row

`leg_id`, `allowed_origins` (`|`-separated), optional `tolerance` (`none` or text).

## Outcome rule addition

Before `tolerance`: when the leg's tolerance is `none` and an entry is reproduced within tolerance → `failed`.
