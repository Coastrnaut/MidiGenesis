# Contract: motif search report (`midigenesis.r6.motif_search_report.v1`)

```json
{
  "schema": "midigenesis.r6.motif_search_report.v1",
  "motif": {"notes": 4, "start_tick": 0, "end_tick": 1440},
  "options": {"min_fragment_notes": 2, "onset_tolerance_ticks": 120, "max_added_per_note": 1, "stretch_max_den": 4,
              "min_stretch": "1/4", "max_stretch": "4/1", "stretch_tick_tolerance": 2, "max_voice_ranks": 8},
  "top_track_index": 0,
  "voices": [{"track_index": 0, "track": "LEAD", "track_id": 1, "voice": "top1", "notes": 20}],
  "occurrences": [
    {"track_index": 1, "voice": "top2", "type": "transposed", "source": false, "track": "PAD", "track_id": 2,
     "bar": 5, "beat": 1, "bar_last": 5, "start_tick": 7680, "end_tick": 9120, "semitones": -5,
     "matched_notes": 4, "motif_notes": 4, "alternatives": []}
  ]
}
```

- Occurrence fields after `voice` are the MG-680 occurrence fields with the same presence rules (`ratio` for augmented/diminished, `added_notes` for varied, `kept_notes`/`motif_offset` for fragmented).
- Order: start_tick, then track_index, then voice order (top1..top8, bottom1..bottom8), then type order.
- Errors: `development.bad_motif`, `development.no_top_voice` (codes of MG-680).
- Determinism: byte-identical for the same input.
