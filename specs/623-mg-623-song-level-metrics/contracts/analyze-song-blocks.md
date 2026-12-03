# Contract: `midigenesis analyze` additive blocks (MG-623)

Existing keys (`metrics`, `melodySource`, `composite`, `hardGatePassed`, `hardGateReasons`, `note`) are unchanged.

```json
"songMetrics": {
  "song.melody_strong_beat_chord_tones": {"value": 1.0, "raw": 1.0, "unknown": false, "confidence": 1.0,
                                          "kind": "guard", "explanation": "..."}
},
"melodyChordFit": [
  {"track": "LEAD", "role": "lead", "notes": 210, "chord_tone_time": 0.912, "strong_beat_chord_tones": 1.0,
   "in_scale_time": 1.0, "range": [60, 79]}
]
```

- `songMetrics`: the eight `song.*` metrics in registry order (JSON object keys).
- `melodyChordFit`: every pitched non-drum track with notes, score order; field names and rounding-free values match
  `docs/lab/songs/fit.py` (fit.py rounds to 3 decimals); `strong_beat_chord_tones` is `null` when the track has no
  strong-beat note.
