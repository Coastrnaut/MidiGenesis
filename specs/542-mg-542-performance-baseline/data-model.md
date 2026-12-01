# Data model: MG-542 Performance baseline

Report (JSON object, schema `mg.studio.baseline.v1`):

| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.studio.baseline.v1` |
| metadata.cpu | string | non-empty |
| metadata.logical_processors | int | >= 1 |
| metadata.physical_memory_bytes | int | > 0 |
| metadata.os | string | product name + kernel version |
| metadata.compiler | string | `MSVC <full version>` |
| metadata.qt | string | runtime Qt version |
| metadata.build_config | string | `Release` required for a baseline |
| metadata.platform | string | Qt platform plugin |
| metadata.revision | string | non-empty, no spaces |
| metadata.timestamp_utc | string | ISO 8601 `YYYY-MM-DDTHH:MM:SSZ` |
| metadata.load_before / load_after | number | 0..1 |
| metadata.loaded_host | bool | load_before > 0.5 or load_after > 0.5 |
| journeys[] | array | exactly paint, edit, save, open, generate, playback (any order, each once) |

Journey:

| Field | Type | Rule |
|---|---|---|
| name | string | one of the six |
| description | string | non-empty |
| status | string | `ok` or `failed` |
| error | string | only when failed |
| warmup, reps | int | reps >= 1 when ok |
| p50_ms, p95_ms, max_ms, mean_ms | number | ok: 0 <= p50 <= p95 <= max; mean <= max |
| peak_working_set_bytes, peak_private_bytes | int | ok: > 0 |
| output_hash | string | ok: 64 lowercase hex |

No field holds a user name, path, key or e-mail.
