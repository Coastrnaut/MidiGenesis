# Data model: MG-3616

## Matrix document
`schema` = midigenesis.catalog-verification-matrix, `schema_version` = 1, `scope` (text), `denominator` (number of
registered ids), `edge_contexts` (11 names), `exceptions_file`, `entries` (sorted by id).

## Entry
| Field | Rule |
|---|---|
| id | registered id |
| class | profile, action, selector or other (catalogClass) |
| enabled | bool |
| status | `verified` (no gaps), `verified with gaps` (gaps listed), `not executed` (disabled) |
| checks | fixture (pass/fail/gap), replay, state_isolation, serial_vs_concurrent (pass/fail), edges {context: verdict} |
| tests | named ctest entries |
| gaps | strings naming each gap and its disposition |

Edge verdicts: `pass`, `refused: <code>`, `throws (declared defect)`, `output defect (declared): <reason>`,
`skipped (declared undefined behaviour)`. Any UNDECLARED verdict fails the check and is never committed.

## Declared exception
`id`, `context`, `kind` (throws | output | skipped | source-only), `reason`.
