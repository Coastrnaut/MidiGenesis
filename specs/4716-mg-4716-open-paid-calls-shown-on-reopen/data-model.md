# Data model: MG-4716

## Call record line (`mg.studio_api_call/1`, unchanged schema id)

Open line as today (`src/ai/api_verb_route.cpp:219-237`) plus one optional field:

| Field | Rule |
|-------|------|
| `journal` | **new**, `"project"` when the reservation is in the project's journal; absent on old lines = the shared journal |

## OpenCall (`include/midigenesis/ai/api_verb_route.h:80-87`)

| Field | Change |
|-------|--------|
| id, call, project, model, keyLabel, at | unchanged |
| worstMicros | **new**, from `worst_micros` (0 when missing) |
| mock | **new**, from `mock` |

## Files under `claude-api/`

| Path | Role | Writes after MG-4716 |
|------|------|----------------------|
| `budget-journal.jsonl` | shared journal (earlier versions) | only settlements of its own held reservations |
| `projects/<key>/budget-journal.jsonl` | **new** project journal | every new reservation of that project |
| `projects/<key>/calls.jsonl` | call records | unchanged |
| `limit.lock` | **new** folder lock while the limit is checked and the reservation written | created and released per send |

## Limit check

`room = cap - (sum over the shared journal and every other project journal of settled + held + reserved)`, clamped at 0;
passed as `potCapMicros` to the project journal's reservation.
