# Data model: MG-3049

- **Plan section**: label (MGL identifier), bars, harmony (white-space separated chords, one per bar).
- **Plan track**: role, instrument, engine.
- **Migrated document**: sections (name, bars, harmony name); harmonies (name, bars: one chord list per bar); tracks
  (name ROLE[_n], role, instrument).
- **Loss**: section name or track position, and what was lost (harmony missing, chord count, chord at bar n, role,
  instrument, program).
