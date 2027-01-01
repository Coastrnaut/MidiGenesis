# Research: MG-4869

- **Decision**: the pedal case is named. **Rationale**: `eventOrderRank` writes controllers before note ends at one tick; another order changes stored songs.
  **Alternatives**: move the pedal by one tick (changes the person's data without a word).
- **Decision**: a long gap is written in steps with empty text events. **Rationale**: a MIDI file holds at most 0x0FFFFFFF ticks between two events, and an
  empty text event has no sound and no meaning in every reader. **Alternatives**: refuse the export (the person can't save the song); an empty track name (would rename the track).
- **Decision**: UTF-16 is decoded, Shift JIS is only named. **Rationale**: UTF-16 needs no table; Shift JIS needs one of about 7,000 letters.
  **Alternatives**: the system's converter (differs between systems, so the same file would give different songs).
- **Decision**: the limit for chart numbers is 1,000,000. **Rationale**: products with metre and unit stay inside the number types; the largest chart numbers in use
  are velocities, bars and steps far below it. **Alternatives**: only the 32-bit range (metre times 16 still wraps).
- **Decision**: a name is judged by asking the system for the full name. **Rationale**: Windows drops blanks and points at the end itself; other systems return
  the name unchanged, so no system switch is needed. **Alternatives**: refuse such names everywhere (they are valid on Linux and macOS).
- **Decision**: forbidden XML characters are left out. **Rationale**: XML 1.0 has no way to write them, not even as a reference.
