# Research: MG-3752

- **Decision**: No-op = `added` and `removed` empty in the core result. **Rationale**: these are the note-level diff
  the core already computes; the TAKE rewrite is text only. **Alternatives**: compare exported MIDI (rejected: slower,
  same answer).
- **Decision**: Keep `replaced`, `note_count` and the rest; set `source`, `source_sha256`, edit trace `after_sha256` to the
  parent. **Rationale**: chart_write.cmake reads `replaced` on a replay; review scripts compare `source_sha256` with the
  written file.
- **Decision**: Overlap per bar by onset, ranges [min, max] of pitches, drum lanes skipped (channel 9 / dialect
  drumLanes), only bars where the overlap is new. **Rationale**: F#10 (b) is about registers in the same bars; old
  overlaps are the parent's arrangement.
- **Decision**: Lane identity by track order: `toComposition` gives one track per dialect lane in dialect order.
- Measured before (slot binary): `--transpose 0` on BASS section 3 gives source_sha256 dcaa6b3e... while the parent is
  c6133599... (`replaced` 65, `added`/`removed` empty).
