# Data model: MG-4161

- `VersionDiff::renumbered`: list of (old note number, new note number), sorted by old number.
- `NoteChange::fields` may hold `release_velocity` (sorted list: articulation, duration, motif, pitch, release_velocity,
  start, track, velocity).
- `VersionDiff::song` may hold `setting:pad_bass_guard`, `setting:pad_bass_one_note_riff`.
- Merge `left_out` may hold `chord:<tick>` and `section:<bar>` with reason `outside_scope`, and the settings with
  `both_changed` / `outside_scope`; `taken` may hold `setting:<name>`.
