# Data model: Section clips start with the bend in force

| `clips[].start_state[]` (only when not empty) | Meaning |
|---|---|
| `track` | track number in the project, from 1 |
| `target` | `pitch_bend` or `channel_pressure` |
| `value` | bend -8192..8191 (0 = centre), pressure 1..127 |
