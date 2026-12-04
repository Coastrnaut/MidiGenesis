# Data model: MetricCard (MG-646)

## MetricCard (one per MetricSpec, field `card`)

| field | type | rule |
|---|---|---|
| construct | text | non-empty; `estimates: <direction>` unless overridden |
| status | EvidenceStatus | `checked`, `literature-only` or `unchecked`; default `unchecked` |
| reference | text | non-empty; `checked`/`literature-only` must contain `docs/lab/paper/` |
| failureModes | text | non-empty; `none recorded (no validity check)` when nothing is stated |
| interpretation | text | exactly `diagnostic, not quality` |

Relationships: owned by MetricSpec (1:1). Later features add fields (R6-138 relation declarations, R6-147
documentation cards); no separate table.

State: static data built once with the registry; no transitions. A status changes only by a code change citing a new
docs/lab/paper check.

## Export (docs/metrics/metric-registry.json, per metric)

`"card": {"construct": str, "evidence_status": "checked"|"literature-only"|"unchecked", "reference": str,
"known_failure_modes": str, "interpretation": "diagnostic, not quality"}`

## Validity table (docs/lab/engineering/rounds/round6/metric-validity.md)

Header, interpretation statement, status counts, then one row per metric in registry order:
`| # | id | family | construct | evidence status | reference | known failure modes | interpretation |`.
