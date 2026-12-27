# Contract: `mg_evidence arm-check` (MG-1341)

```text
mg_evidence arm-check --cells FILE [--json]
```

Read-only; no program start, no network. Input: `mg.evidence.arm_cell/1` lines (data-model.md).

Text output: one line per arm `<arm> (<kind>): <state>, <cells> cells, <pass> pass, <fail> fail, <not_run> not_run`,
one line per refusal `<cell>: <reason>`, then `default verdict: <verdict>`.

| Exit | Code | When |
|------|------|------|
| 0 | - | no refusal |
| 5 | `evidence.arm_check.<reason>` | any refusal (first reason in the code, all in the output) |
| 2 | `evidence.usage` | option missing |
| 7 | `evidence.arm_check.input` | file missing, unreadable, or a line that is not an arm cell (`malformed`) |

Reasons: `malformed`, `not_run_required` (optional cell with backend_available false and outcome pass or fail),
`mock_relabelled_live` (label live with a route other than host_live), `arm_route_changed` (cells of one arm with
different route, backend or label), `default_changed` (default verdict over all cells differs from the verdict over
default-arm cells only).
