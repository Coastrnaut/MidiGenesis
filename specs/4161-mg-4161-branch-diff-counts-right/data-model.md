# Data model: MG-4161

- `VersionDiff::renumbered`: list of (old note number, new note number), sorted by old number.
- `NoteChange::fields` may hold `release_velocity` (sorted list: articulation, duration, motif, pitch, release_velocity,
  start, track, velocity).
- `VersionDiff::song` may hold `setting:<name>` for each differing song setting (the merge's rule, MG-4159).
- Merge `left_out` may hold `chord:<tick>` and `section:<bar>` with reason `outside_scope`, and the settings with
  `both_changed` / `outside_scope`; `taken` may hold `setting:<name>`.
