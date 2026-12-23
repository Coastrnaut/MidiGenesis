# Data model: MG-3372

## Drift (in the error result of a refused regenerate, and in an accepted take)

| Field | Rule |
|------|------|
| `compared_take` | n of the newest earlier take with the same `plan_sha256` and `seed` |
| `first_difference` | {track, track_name, event, recorded {tick, event}, replayed {tick, event}}; null when compared by hash only or unreadable |
| `build_from`, `build_to` | only when the builds differ |
| `reason` | "saved notes not kept" or "saved notes unreadable" (with `first_difference` null), or "edited since take N" (compared with the edited head) |

## Take additions (MG-3361 take)

| Field | Rule |
|------|------|
| `drift_accepted` | true only on a take saved with `--accept-drift` over a drift |
| `drift` | the drift record of that take |
