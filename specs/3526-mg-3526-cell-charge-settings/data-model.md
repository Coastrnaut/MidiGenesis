# Data model: MG-3526

## Bench part (`bench` in mg.factory.attempt/1), schema mg.bench_cell/1

| Field | Type | Rule |
|---|---|---|
| schema | "mg.bench_cell/1" | fixed |
| state | done, stopped, refused, not_run | from the attempt state (FR-003) |
| charge.billed_usd | number or null | per route (FR-004) |
| charge.source | text | per route |
| estimate_usd | number or null | the one call's route estimate (send_identity.cell.cost_estimate_usd) |
| settings.route, model, effort, cli_version, sheet | text | from the arm and route identity ("" when not set) |
| settings.max_tokens, wall_limit_s | integer | from the arm |
| settings.sheet_sha256, binary_sha256 | text | "" when not set |
| reached_model | boolean | a model answered (served model or reported usage) |

## Cells line (`factory cells --run`)
{cell, title, attempt, old, bench}. old true: bench = {state} only (mapped from the record state).
