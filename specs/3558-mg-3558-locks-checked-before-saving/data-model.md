# Data model: MG-3558

No stored data changes. In memory:

- **Song before, song after**: two compositions.
- **Refusal**: code `locks.refused` and one text. The text has one part per touched lock, in the order of the rule: tracks, notes, chords, sections, region locks, lost region locks.
- **Locked span** (beat-feel): a range of ticks `[start, end)` of a locked section, or of a region lock that protects notes and covers the track.
