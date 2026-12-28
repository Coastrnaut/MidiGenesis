# Data model: A lane can be locked by its name or id

No stored format changes. The song's tracks keep `id` (stable id), `name` and `locked`.

| Thing | What it holds | Rule |
|---|---|---|
| `--track` text | up to 256 characters | a whole id (MG-4870's rule) is a track id; in stage 2 any other text is a lane reference |
| Lane reference | a name or `id:N` | resolved by the lane rules to exactly one track or refused (lane.ambiguous, lane.unknown) |
| Lock flag | `Track::locked` | set or cleared once per command; one `lock_change` version on success, none on refusal |

State: unlocked → (lock add) → locked → (lock remove with --allow-lock-override) → unlocked. Setting the state a track
already has is refused as "already locked" / "already unlocked".
