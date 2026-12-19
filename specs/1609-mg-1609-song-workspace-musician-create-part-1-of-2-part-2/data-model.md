# Data Model: Arrange idea clips into a song form

- **IdeaClip**: id (1..64 bytes, unique), version text, startBar (0-based), bars (1..64).
- **ClipSource**: id, the clip version's song, startBar, bars (resolved, verified content).
- **FormSlot**: clip id, section type (1..32 bytes), optional name (<= 64 bytes).
- **ClipArrangement**: the arranged song (head settings, new notes, chords and sections), form letters, shortened-note
  count, per-slot section.
