# Data model: Engine, analyzer and export metamorphic suite (MG-715)

## Verdict
| Field | Type | Rule |
|---|---|---|
| component | string | engine id, analyzer id or export component |
| relation | string | suite relation name (see contracts/verdicts.md) |
| verdict | enum | `holds`, `fails`, `not_declared`, `not_checkable` |
| cases | int | cases attempted (0 for not_declared) |
| applied | int | cases the transform applied |
| inapplicable | object | reason -> count |
| counterexample | string | required when verdict = fails: case, expected, actual |
| reason | string | required when not_declared or not_checkable |

Verdict rule: not_declared when the relation is not declared for the component; otherwise not_checkable when applied
is 0; fails when any applied case mismatches (first mismatch kept); holds otherwise.

## Verdict file
`{schema: "midigenesis.r6.metamorphic_verdicts.v1", suite, inputs, verdicts: [Verdict]}`; verdicts sorted by
component then relation; written with dump(2) and LF.
