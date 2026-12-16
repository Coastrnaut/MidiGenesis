# Data model: the compared tracks

| Field | Type | Meaning |
|---|---|---|
| `id` | text | the album track |
| `branch` | text or null | id of the branch that holds the track's song; null without a song |
| `song_revision` | text or null | the version whose notes were compared; null without a song |

Rules: one row per album track, in album order; `branch` and `song_revision` come from one read; both are null or neither is.
