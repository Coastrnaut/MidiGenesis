# Data model: MG-4210

## Plan of a run (`run.json`, schema unchanged)

| Field | Kind | Rule |
|---|---|---|
| `dialect` | `funk`, `industrial` or `mixed`; optional | Present only when `--dialect` was given while the folder was planned. Part of the plan hash. Never changed later. |

## Which dialect a run uses

| Plan | Given now | Result |
|---|---|---|
| none | none | `unknown`, as before (a brief pool: the pool's own) |
| none | funk | `run`, `rerun`: funk, as before. `plan`: refused |
| funk | none | funk |
| funk | funk | funk |
| funk | industrial | refused, `factory.dialect_changed` |

## Note of a held song (`record.json`, `joined.note`)

The place of the cut as before; when no dialect is known, the reason follows it. The words are in [contracts/dialect.md](contracts/dialect.md).
