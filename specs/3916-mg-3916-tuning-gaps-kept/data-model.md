# Data model: MG-3916

- `SmfTuningGap`: track, trackName, notes (the notes without a channel of their own, as today), `keyTuned` (of these, kept by key
  tuning), `notKept` (of these, left on the channel's bend: a same-key overlap or a bend that changes during the note on every
  channel of the part). The unreadable-record entry keeps track -1 and notes 0.
- Export report items, target the MIDI file, kind `tuning_gap`, track = the part:
  - `changed` with "<k> notes tuned by key, not by bend" when keyTuned > 0;
  - `dropped` with "<n> notes kept on the channel's bend (same key overlap or bend change during the note)" when notKept > 0;
  - `dropped` with "the tuning record cannot be read" (track -1) for the unreadable record.
- `describe()`: "... <k> tuned by key" is appended to the existing gap line when keyTuned > 0.
