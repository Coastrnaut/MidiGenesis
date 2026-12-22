# Data model: MG-1525

- **Drop item** (unchanged, MG-648): target, kind, disposition, track, trackName, tick, pitch, detail.
- **Per-file rule**: target `*.mid` -> kind not in the score-only list; target `score.musicxml` -> kind not in the
  MIDI-only list; same_pitch_overlap -> a note-on (pitch, tick) in that file; key_change of a MIDI file -> a key
  signature at its tick in that file.
- **Totals**: sum over targets of item counts == `total`.
