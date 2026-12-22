# Data model: MG-3384

## TempoBeat (part of SongPlan, optional)

| field | type | rule |
|---|---|---|
| quartersPerBeat | number | > 0, not 1 (a quarter beat is not recorded) |
| perMinute | number | > 0; the number as written (midpoint for a range) |
| written | text | non-empty; the prompt text that stated the tempo |

Validation on load: |clamp(perMinute x quartersPerBeat, 40, 200) - tempo| <= 0.01, else `plan.tempo_beat`.
