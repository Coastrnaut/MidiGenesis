# Data model: MG-1340

## Arm registration (`mg.evidence.arm_registration/1`, new; researcher-written)

| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.evidence.arm_registration/1` |
| arm | string | non-empty, one arm (e.g. `claude-direct-mgl`) |
| k | integer | 1..100 |
| briefs | array of string | 1..200 ids, unique |
| repairs | integer | must be 0 for a one-shot arm |
| model | string | non-empty (e.g. `claude-opus-5-5`) |
| effort | string | non-empty (`low`..`max`) |
| registered_worst_usd | number | >= 0, finite |
| cap_usd | number | > 0, finite |

Any other field is ignored. A missing or out-of-range field, a duplicate brief or a non-object document is malformed
(exit 3, `evidence.arm_registration.malformed`, naming the field).

## Dry-run record (`mg.real.dry_run/1`, existing; read only)

Fields read (tests/tools/real_validation.cpp:2199-2214 and 6589-6598): `schema`, `command`, `model`, `effort`, `repairs`,
`mock`, `sent`, `transport_spy` (object of integers), `cells[]` {`cell`, `arm`, `prompt`, `seed`, `requests`,
`worst_usd`}, `run_worst_usd`, `verdict`. A wrong schema, no `cells` array or an empty one is malformed (exit 3).

## Rules (checked in this order; every failing rule reported)

| # | Code suffix | Fails when |
|---|---|---|
| R1 | `command` | `command` != "bench" |
| R2 | `mock` | `mock` is true |
| R3 | `not_dry` | `sent` != 0 or any `transport_spy` counter != 0 |
| R4 | `verdict` | `verdict` != "accepted" |
| R5 | `model` | `model` or `effort` differs from the registration |
| R6 | `repairs` | dry run `repairs` != 0 (a registration with repairs != 0 is malformed, exit 3) |
| R7 | `arm` | any cell's `arm` != registration `arm` (first offending cell named) |
| R8 | `brief_unregistered` | a cell's `prompt` is not in `briefs` |
| R9 | `plan_count` | a registered brief has a cell count != k (each such brief named with found and k) |
| R10 | `seed_repeat` | a brief has two cells with the same `seed` |
| R11 | `budget_sum` | abs(micros(run_worst_usd) - sum(micros(cell worst_usd))) > number of cells |
| R12 | `budget_registration` | abs(micros(run_worst_usd) - micros(registered_worst_usd)) > number of cells |
| R13 | `budget_cap` | micros(run_worst_usd) > micros(cap_usd) |

micros(x) = ceil(x * 1e6 - 1e-6) (the paid tool's `worstMicrosOf`).

## Check report (`mg.evidence.arm_registration_check/1`)

`schema`, `verdict` (`accepted` | `refused`), `arm`, `k`, `briefs` (count), `cells` (count), `per_brief` (object brief
-> cell count, registration order), `run_worst_micros`, `cell_sum_micros`, `registered_worst_micros`, `cap_micros`,
`reasons[]` {`code`, `brief`?, `found`?, `expected`?, `message`}. Compact canonical JSON, LF-terminated.
