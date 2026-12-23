# Data model: MG-3375

## Segment (`chord_fit.segments[]`, only with `--segments`)

| Field | Rule |
|------|------|
| `track` | track name |
| `note` | 0-based index in the track's stored notes |
| `pitch` | MIDI pitch |
| `start`, `end`, `ticks` | the part's tick range, end exclusive; ticks = end - start > 0 |
| `chord` | {symbol, start} of the chord sounding over the part; null when none |
| `chord_tone` | true or false; null when `chord` is null |

## Track addition (`chord_fit.tracks[]`, only with `--segments`)

| Field | Rule |
|------|------|
| `span_chord_tone_count` | chord-tone segments / covered segments, rounded to 6 places; null when no covered segment or no chord map |
