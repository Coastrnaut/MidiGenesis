# Contract: plan marks round trip

| Test | Pass when |
|------|-----------|
| `backlog.cap_0502.ac05_plan_fields_round_trip_midi` | prints `plan_marks_roundtrip_check: OK`; chords, sections (energy, tension), motifs and roles equal after `studio export --format mid --song-marks` and import; the export without marks equals `writeSmf(compositionToSmf(score, V3))`; one broken section mark gives one `import.plan_mark_ignored` and keeps the rest; planted `energy-dropped` is refused |

CLI contract change: the `song_marks` option of `studio export` now also writes sections and motifs (description and catalogue updated).
