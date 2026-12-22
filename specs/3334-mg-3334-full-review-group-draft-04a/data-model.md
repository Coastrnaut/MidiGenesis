# Data model: MG-3334

- **NoteEvent**: id (smf.diff.note_lost | note_added | note_length | note_velocity), track (name), channel, bar, beat,
  offset, tick, pitch, exact (bool, false when B's tick did not scale exactly), a {duration, velocity} or null,
  b {duration, velocity} or null. Order: tick, track, pitch, id.
- **ExportRisk**: id (smf.overlap_shortened | smf.overlap_moved | smf.key_approximated | smf.tuning_gap), track (0-based,
  -1 none), track_name, pitch (-1 none), bar, beat, offset, tick, from, to, ticks_lost, notes, detail.
