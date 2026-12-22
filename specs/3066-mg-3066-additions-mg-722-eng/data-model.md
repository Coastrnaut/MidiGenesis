# Data model: MG-3066

## Parameter
| Name | Form | Range | Default |
|---|---|---|---|
| max_seconds (`--max-seconds`) | whole number as text | 0..86400 | none (no budget) |

## result.time_budget (only with the parameter)
| Field | Type | Meaning |
|---|---|---|
| max_seconds | integer | the given budget |
| stopped | boolean | true when at least one pair was not run for the budget |
| pairs_not_run | integer >= 0 | pairs skipped with reason time_budget |

## result.skipped entry (existing kind)
`{metric, relation, reason}`; new reason `time_budget`.

## Outcome rule
violations > 0 -> `violations`; else any pair not run for the budget, unchecked pairs or other skips -> `incomplete`; else `pass`.
