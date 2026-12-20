# Data model: Exclusive solo

- **Track.solo** (existing, saved with the song): after `setExclusiveSolo(c, id)`, `solo == (track.id == id)` for every
  track. No other field changes. Undo restores the earlier flags (one document snapshot).
