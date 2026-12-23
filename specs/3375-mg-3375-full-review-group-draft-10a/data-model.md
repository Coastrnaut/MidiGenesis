# Data model: MG-3375

## Segment (`chord_fit.segments[]`, only with `--segments`)

| Field | Rule |
|------|------|
| `track` | track name |
| `track_index` | 0-based place of the track in the song |
| `note` | 0-based index in the track's stored notes |
| `pitch` | MIDI pitch |
| `start`, `end`, `ticks` | the part's tick range, end exclusive; ticks = end - start > 0 |
| `chord` | {symbol, start} of the chord sounding over the part; null when none |
| `chord_tone` | true or false; null when `chord` is null |

## Track addition (`chord_fit.tracks[]`, only with `--segments`)

| Field | Rule |
|------|------|
| `track_index` | 0-based place of the track in the song |
| `span_chord_tone_count` | chord-tone segments / covered segments, rounded to 6 places; null when no covered segment or no chord map |

## Report addition (`text`, only with `--segments` of the studio command)

The outcome line and one line per track (contract); printed instead of the report when `--json` is not given.
