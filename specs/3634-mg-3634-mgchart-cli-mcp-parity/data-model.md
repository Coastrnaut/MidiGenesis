# Data model: MG-3634

## Parity row (`mg.chart.cli_mcp_parity/1`, field `rows[]`)

| Field | Values | Rule |
|---|---|---|
| cli | CLI command and form, or `-` | present in the CLI usage text when it is a `midigenesis` chart command |
| tool | tool name, or empty for a CLI-only row | native tools exist in the registry; review-stdio tools appear in morph_stdio.py |
| server | `native`, `review-stdio`, `cli-only` | |
| cli_inputs | `files`, `project`, `store` | |
| tool_inputs | `inline`, `opaque-id`, `none` | `none` only for CLI-only rows |
| refusal | refusal code family, e.g. `chart.write.*` | shared by both sides |
| cancellation | `budget`, `action`, `none` | |
| status | `parity`, `cli-only`, `mcp-only`, `pending:MG-NNNN` | leaving `parity` is a breaking change (new schema version + MG id) |
| note | the documented difference | required for CLI-only rows |

Uniqueness: (cli, tool) is unique.

## Run workspace (read by the shared monitor)

- Review runner: `experiment.json` (32-hex `run_id`), `result.json` (`mg.experiment.result/1`, optional before the first
  write), `cancel`. States: queued (no result), running, paused, completed, retained, failed; an explicit `state` wins.
- Lifecycle controller (MG-3629): `plan.json`, `run.json` (`mg.experiment.run/1`, explicit `state`), `cancel`
  (`mg.experiment.cancel/1`), `result.json`.
- Cancel transition: only queued or running -> cancel requested; any other state -> `monitor.cancel.not_running`.
