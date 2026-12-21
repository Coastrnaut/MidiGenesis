# Data model: MG-2122

- **Bass guard table** (`mg.bass_guards.v1`), each band in the existing `GuardBand` shape:
  - `bass_collapse`: alarm; code `evolve.guard_alarm.bass_collapse`; fires on note ratio < 0.5 or one-pitch collapse
    (>= 4 notes after, >= 2 distinct pitches before); value = note ratio (ratio case) or distinct pitches (pitch case).
  - `bass_note_floor`: reject, floor 0.5 on the note ratio; code `evolve.guard.bass_note_ratio`.
- **Bass measures**: notes before, notes after, distinct pitches before and after, ratio (after / before, only when
  before > 0).
- **Finding**: existing `GuardFinding` (band, code, level, scope = region label, value, bound, message).
- Regions: existing `GuardRegion`; only tracks whose role is Bass are checked.
