# Data model: MG-4195

- **Muted part line** (text, one per muted track, song order): number = index + 1; name = track name, or the role name
  when empty; count = number of notes ("1 note", "N notes", "no notes"); state = in the MIDI files (no option) or left
  out (`--exclude-muted`).
- No stored data, no file format change.
