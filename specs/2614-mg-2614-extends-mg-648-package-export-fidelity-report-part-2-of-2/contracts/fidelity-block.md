# Contract: export_report.json "fidelity"

```json
"fidelity": {"formats": [
  {"target": "full_composition.mid", "read_back": {"ok": true, "error": ""}, "files": 1, "notes": 9, "read": 9,
   "matched_intervals": 9, "overlaps": 0, "drop_items": 0,
   "losses": {"articulation": 3, "note_added": 0, "note_length": 0, "note_missing": 0, "note_start": 0, "velocity": 0}},
  {"target": "tracks", ...}, {"target": "score.musicxml", ...}]}
```
Written after `interchange`. Without a score: the score entry has `read_back.ok` false and error "not written".
