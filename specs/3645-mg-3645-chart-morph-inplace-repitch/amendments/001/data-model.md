# Data model: MG-3645 amendment 001

## Migration row (tests/catalog/metadata-migrations.json → `migrations[]`)

| Field | Rule |
|-------|------|
| `id` | The catalogue id. |
| `param` | Required for parameter kinds; absent for class rows. |
| `kind` | An FR-4 kind: removed, param_removed, unit, bounds, default, integer, surface or class. |
| `from`, `to` | Required for `class` rows. They equal the baseline class and the committed class (FR-004). |
| `commit` | The short sha that first put the change into the committed snapshot. |
| `reason` | Not empty. A row without a reason is ignored. |

## Baseline (tests/catalog/metadata-baseline.json)

A byte-for-byte copy of tests/catalog/metadata.json at 3dfe8f526, with 292 entries. It is never written by a tool.
