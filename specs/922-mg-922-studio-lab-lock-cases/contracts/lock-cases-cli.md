# Contract: `studio lab lock-cases` and `studio auto log --trace`

## studio lab lock-cases --mode e06|e60 [--json]
Family mg.studio.cli/1, both hosts, side effect `read`, base revision `none`, no song needed.

| exit | when | error code |
|---|---|---|
| 0 | the case set | |
| 1 | internal failure | |
| 2 | no `--mode` or a mode other than e06/e60 | `studio.usage.mode` (or the schema refusal) |

Result: data-model.md "Lock-case result". Examples: `--mode e60` (0), `--mode e99` (2).

## studio auto log --project P --run N [--trace [--trace-budget B] [--census-runs N1,N2,...]] [--json]
Existing exits {0, 1, 2, 3, 4, 5, 7}; without `--trace` the result is unchanged.

| exit | when | error code |
|---|---|---|
| 2 | `--trace-budget` or `--census-runs` without `--trace` | `studio.usage.trace` |
| 2 | `--trace-budget` outside 1..64 | `studio.usage.trace_budget` |
| 2 | `--census-runs` not 1 to 64 run numbers from 1 | `studio.usage.census_runs` |
| 5 | `--run` or a census run with no autonomous run | `orch.auto.run_unknown` |

Result additions: `trace` (data-model.md "Trace"), `census` with `--census-runs`. Parameters (MCP and `--params`):
`trace` boolean, `trace_budget` integer 1..64, `census_runs` string.
