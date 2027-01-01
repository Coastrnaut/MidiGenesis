# Data model: What the operator sees of spend (MG-1338)

## DuplicateRoleGroup (`duplicateRoleBudgets`)

| Field | Type | Rule |
|-------|------|------|
| `session` | string | the session label |
| `key` | string | ASCII lower case, outer spaces trimmed |
| `roles` | string[] | the stored roles of the group, sorted, at least 2 |

JSON in `budget show`: each session gains `diagnostics: [{code: "studio.budget.duplicate_role", session, key, roles, message}]`
(empty list when none). No other session field changes.

## HeldReservation (`heldShareReservations`)

| Field | Type | Rule |
|-------|------|------|
| `id` | string | the dispatch line's `id` (request name) |
| `utc` | string | the dispatch line's `utc`, or `missing` |
| `held_micros` | int64 | `worstMicrosOf(worst_usd)` |
| `role` | string | `""` when absent |
| `provider` | string | as written |
| `key`, `key_held_micros` | string, int64 | the key that the dispatch line names and the amount held on it; "" and 0 on older lines |
| `resolution` | `awaiting_result` \| `journal_settled` \| `journal_missing` | from the journal (research R3) |
| `next_step` | string | the operator step for the resolution, no path |

Share JSON gains `held: [HeldReservation]` and `unreadable_lines: [int]` (1-based line numbers). Text: one line per held reservation, after the
share line.

## RingHeld

`key_ring.reserved_by_key: [{label, reserved_micros, attributed_micros}]`, `key_ring.held_attributed_micros`,
`key_ring.unattributed_micros` (>= 0), `key_ring.overattributed_micros` (>= 0), `key_ring.open_carryovers: [{id,
from, to, refused_at}]` when MG-1377's field exists.

## SongCostView (split, `mg.factory.song_cost/1`)

`{schema, run, mock, accepted_by, attempted_songs, accepted_songs, total, at_least, per_attempted_song,
per_accepted_song, per_accepted_reason, latency: {attempts: Dist, accepted_songs: Dist}, routes: [{route, attempts,
cost, wall_seconds}], songs: [{cell, accepted, attempts, cost, at_least, wall_seconds, wall_missing}]}`, with
`Dist = {count, min, p50, p90, max, missing}` in whole seconds. Costs are MG-1376's figures.
