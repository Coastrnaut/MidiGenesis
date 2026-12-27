# Contract: `midigenesis analyze FILE --by-role`

Adds `byRole` (array) to the output; nothing else changes. Without `--by-role` the output is byte-identical to today, with or without `--all`.

```json
"byRole": [
  {"role": "drums", "parts": ["Drums"], "notes": 64, "rules": "default", "metricCount": 140,
   "metrics": {"harmony.scale_alignment": {"value": 0, "unknown": true, "confidence": 0, "explanation": "..."}, "...": {}}},
  {"role": "bass", "parts": ["Bass"], "...": "..."},
  {"role": "lead", "parts": ["Lead"], "...": "..."}
]
```

- One entry per role with at least one part, TrackRole order.
- `metrics` holds every metric `analyze --all` lists, the same ids and entry shape; each entry equals what `analyze --all` gives for a file holding only that role's parts and the song's chords, sections, key, tempo and metre.
- Unknown stays unknown (`unknown: true`), never a 0 read as a value.
- Not read by the CHART, ranges, stored scores or gates.
