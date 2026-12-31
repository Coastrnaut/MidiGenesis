# Contract: one track of `melodyChordFit` in `midigenesis analyze`

| Field | Song with chords (unchanged) | Song without chords |
|---|---|---|
| `track`, `role`, `notes`, `range`, `in_scale_time` | value | value |
| `chord_tone_time` | number from 0 to 1 | null |
| `strong_beat_chord_tones` | number from 0 to 1; null without a strong-beat note | null |
| `reason` | absent | "no chord map" |
