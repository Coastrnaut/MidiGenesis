# Contract: `coverage` in `midigenesis analyze` (schema mg.coverage_report/1)

Shown in the normal output when the song has a part; never with `--all`. Read-only; no CHART, range, score or gate reads it.

```json
"coverage": {
  "schema": "mg.coverage_report/1",
  "about": "playing: sounds in at least 2 bars (or the only bar); stray: has notes in at most 1 bar of a longer song; silent: no notes. This is not the song-wide instrumentation coverage.",
  "song_bars": 16,
  "parts": [{"part": "Lead", "role": "lead", "notes": 1, "bars_sounded": 1, "state": "stray"}],
  "playing_parts": 3, "parts_total": 4, "full": false,
  "roles": [{"role": "lead", "parts": ["Lead"], "state": "stray"}]
}
```
