# Contract: lane locks (MG-3583)

`setLaneLock(song, ref, locked)` -> index of the lane, or the findLane error (`lane.ambiguous`, `lane.unknown`) with the song unchanged.

Lock summary JSON (`locks`):

| Song | `tracks` | `track_ids` |
|---|---|---|
| "Lead" locked, names unique | ["Lead"] | absent (bytes as before) |
| "Horn" (id 31) and "Horn" (id 32), id 32 locked | ["Horn"] | [32] |
| both locked | ["Horn", "Horn"] | [31, 32] |
| a locked lane named "" (id 5) | [""] | [5] |

Summary comparisons (template alternatives, document bridge): a lock key `track:id:<n>` per `track_ids` entry, beside `track:<name>`.
