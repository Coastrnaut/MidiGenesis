# Contract: raw semitones

report.json target (semitone metric): `"units": "semitones"` and, with a scale, `"rawLow": 12, "rawHigh": 36`.
report.json valid candidate (cycle has a semitone target): `"raw": [null, 18]` aligned with `"values"`.
report.md target row: `| `pitch.range_semitones` | 0.2000 .. 0.6000 (12 .. 36 semitones) | ...`.
report.md candidate cell: `0.3000 (18 semitones)`.

`lab_tool raw-semitones ROOT`: `lab raw-semitones: c04 band and -002 (18 semitones beside 0.3000) ok, planted raw-free report refused` (exit 0); else names the defect (exit 1).
