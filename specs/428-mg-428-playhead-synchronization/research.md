# Research: MG-428 Playhead synchronization

- **Decision**: Page-style follow (jump when the playhead nears the right edge) rather than continuous centre
  scrolling. **Rationale**: page jumps keep notes still while reading; DAW follow modes commonly page and are
  interrupted by manual scrolling (S664, S665). **Alternatives**: continuous scroll (more repaint, harder to read).
- **Decision**: Manual horizontal navigation suspends follow until F, seek or a new playback start.
  **Rationale**: acceptance criterion; avoids fighting the musician. **Alternatives**: timed auto-resume (surprising).
- **Decision**: Poll the transport snapshot at about 30 Hz only while playing, display only. **Rationale**: the
  transport emits state changes, not per-frame positions; 30 Hz is below the 60 Hz refresh and keeps the UI thread
  light. **Alternatives**: player position signal (couples the roll to the player), higher rate (no visible gain).
- **Decision**: Exact tempo-map conversion via MG-513 `microsToTickExact` / `tickToMicros`. **Rationale**: no
  drift over long songs; same conversion as the transport's musical position.
