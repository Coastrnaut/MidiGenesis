# Contract: the `context` part of `midigenesis analyze`

Present in `midigenesis analyze FILE` output (not with `--all`). Shape:

```json
"context": {
  "bars": 32,
  "convention": "An accent is a note at least 10 velocity above its track's median. Keys are read from the notes of each section (or 8-bar stretch) alone, drums left out. Coverage counts bars from bar 1 to the end of the last note or section.",
  "roles": [ {"role": "bass", "tracks": ["BASS"], "notes": 128, "accented": 32, "accentedShare": 0.25, "barsCovered": 32, "coverage": 1.0} ],
  "keys": [ {"firstBar": 1, "bars": 8, "label": "A", "key": "C major"}, {"firstBar": 9, "bars": 8, "label": "B", "key": null, "reason": "no notes"} ],
  "keyCoverage": 0.5,
  "metres": [ {"numerator": 4, "denominator": 4, "firstBar": 1, "bars": 8}, {"numerator": 3, "denominator": 4, "firstBar": 9, "bars": 4} ],
  "metreCoverage": 1.0
}
```

Guarantees: every existing key of the `analyze` output keeps its value; `analyze --all` is byte-identical; offline, no provider call.
