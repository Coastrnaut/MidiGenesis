# Data model: Automatic preregistration-deviation report

## Declaration (`scripts/experiments/eNN/declared.json`, optional)

| Field | Type | Used by |
|---|---|---|
| schema | "midigenesis.r6.declared.v1" | - |
| arms | object arm -> planned n (int >= 0) | D1, X1 |
| unit | "case" or "cluster:<name>" | D4 |
| intervals | list of metric names ("primary" or a secondary name) | D3 |
| primary_metric | string | X4 |
| secondary_metrics | list of strings | X4 |
| exclusion_rules | list of reason ids | X2 |
| seeds | list of int | X6 |
| max_units | int | X5 |
| fault_classes | object class -> predicate `{field, op, value}` (op `== != < <= > >= in`) | D5 |
| predictions | list of `{metric, manipulation, direction}` (direction increase, decrease or none) | D8 |
| invariances | object metric -> list of manipulations | D8 |
| parameters | object name -> value | D9 |
| registration | `{kind: internal or external, record: string or null}` | D10 |

Absent field: its checks are listed as not declared.

## Achieved block (`result.achieved`, optional, written by the analysis)

| Field | Type |
|---|---|
| arms | object arm -> achieved n |
| metrics | list of computed metric names |
| fault_cases | list of objects with `class` and the predicate fields |
| effective_parameters | object name -> value |
| diagnostics | `{shown, total}` |

`result.primary.interval_unit` names the unit of the interval (absent means case). `result.secondary` maps a name to
`{interval: [lo, hi], ...}`.

## Attempt lines (attempts.jsonl)

Existing: `check`, `exclusion` (unit, reason), `call`. New: `stats` (function, method), appended after the analysis
in call order, with `seq` continuing.

## Finding

`{"class": "D1".."D10" | "X1".."X6", "name": str, "severity": "minor" | "major", "detail": str}`, sorted by class id
(D before X, then by number) and then by detail.

## Report (`midigenesis.r6.deviations.v1`)

`{schema, entry, entry_sha256, outcome, findings: [Finding], counts: {major, minor}, not_declared: [str],
not_checked: [str], registry: str}`

## State

The section is written when a run finishes and can be regenerated at any time. Text outside the markers is never
changed.
