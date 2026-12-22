# Data model: MG-3847

## Batch request record (existing, `mg.ai.batch/2`)

New optional field `outcome`:

| Field | Values | Written when | Read rule |
|---|---|---|---|
| `outcome` | `"answered"` or `"cancelled"` | only in a record whose `state` is `cancelled` | absent: no outcome (records before this feature, every other state); any other value: `batch.record_invalid` |

`answered`: the provider returned a result for the request other than its cancelled result. `cancelled`: no result, a cancelled result, or results that did not match the batch (none used).

State transition (unchanged): `submitted` -> `cancelled` on Stop.
