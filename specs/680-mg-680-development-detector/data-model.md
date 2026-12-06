# Data model: Development detector (MG-680)

- **Motif**: notes (start, duration, pitch); 3..64 notes after keeping the highest per onset; otherwise
  `development.bad_motif`.
- **Top voice**: one track index chosen by the R6-018 rule; its line = highest note per onset.
- **Occurrence**: type (eight names), track, track_id, bar, beat, bar_last, start_tick, end_tick, semitones,
  matched_notes, motif_notes, source flag, size field per type (ratio, added_notes, kept_notes + motif_offset) and alternatives (losing overlapping readings).
  Field units and JSON names: [contracts/development-report.md](contracts/development-report.md).
- **Development report**: schema, track, track_id, motif summary (notes, first onset, end), options, occurrences
  ordered by start tick.

Relationships: one (song, motif, options) -> one report. Lifecycle: none (pure function).
