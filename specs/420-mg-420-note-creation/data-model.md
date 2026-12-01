# Data model: MG-420 Note creation

- **NewNote** (edit payload): trackId, start (>= 0), duration (>= 1, start + duration <= kMaxTick), pitch (0..127), velocity (1..127).
- **NoteEdit Create**: kind Create, creations (1..kMaxEditTargets), targets empty, scopeToken.
- **RollTool**: Select (default) | Draw. View state.
- **DrawPreview**: active, trackId, start, duration, pitch, velocity, minimum (default) duration.
- **Default velocity**: last selected or drawn note's velocity in the active track; initial 100.
- On apply: each NewNote becomes a Note with a new stable ID from the song's allocator, inserted in canonical order.
