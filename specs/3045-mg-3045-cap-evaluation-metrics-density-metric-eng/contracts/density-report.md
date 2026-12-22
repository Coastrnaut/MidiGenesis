# Contract: `density` in `midigenesis analyze` (not with `--all`)

```json
"density": {
  "schema": "mg.density_report/1",
  "about": "numbers only: how many notes start and how long notes sound (quarter-note beats); not one of the song's density metrics",
  "song_bars": 8, "song_beats": 32,
  "parts": [
    {"part": "Pad", "role": "pad", "notes": 2, "notes_per_bar": 0.25, "sounding_beats": 32, "sounding_share": 1},
    {"part": "Hats", "role": "drums", "notes": 64, "notes_per_bar": 8, "sounding_beats": 16, "sounding_share": 0.5}
  ],
  "sections": [
    {"section": "A", "start_bar": 0, "bars": 4, "notes": 33, "notes_per_bar": 8.25, "sounding_beats": 16, "sounding_share": 1},
    {"section": "B", "start_bar": 4, "bars": 4, "notes": 33, "notes_per_bar": 8.25, "sounding_beats": 16, "sounding_share": 1}
  ]
}
```

Absent when the song has no parts, and with `--all`. Every part entry and every section entry carries all four values; a report without one of them is wrong.
