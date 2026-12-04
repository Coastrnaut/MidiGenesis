# Contract: metric card export, table generator and tests (MG-646)

## Registry export
Every element of `metrics` in docs/metrics/metric-registry.json carries a `card` object (see data-model.md). Existing
fields, order and values are unchanged. Schema: docs/metrics/metric-schema-v1.json documents `card` (optional object,
additive, schema id stays `mg.metrics.v1`).

## Generator / checker `scripts/metric_validity_table.py` (run with `python -I`)

| invocation | effect | exit |
|---|---|---|
| `write` | renders the table from the export and writes docs/lab/engineering/rounds/round6/metric-validity.md | 0; 1 if the export has card defects (nothing written) |
| `check` (default) | validates cards, compares the committed table with a fresh render, runs negative self-checks; prints `metric validity table: OK (...)` | 0 OK; 1 with one line per defect |

Defect messages name the metric id (card defects) or the first differing line (stale table). No product exit code or
diagnostic code is added.

## CTest
- `core.r6_metric_validity`: prints `r6_metric_validity_check: OK`; nonzero exit with `<id>: ...` lines on defects.
- `governance.r6_metric_validity_table`: PASS_REGULAR_EXPRESSION `metric validity table: OK`.
