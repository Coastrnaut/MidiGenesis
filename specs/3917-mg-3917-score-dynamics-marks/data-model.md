# Data Model: Score dynamics marks (MG-3917)

**ScoreMark** (export-internal, per part)
- `tick` (Tick): where the mark sits; 0 <= tick <= end of score.
- `kind`: wedge-crescendo | wedge-diminuendo | wedge-stop | pedal-start | pedal-stop | words-rit | words-accel.
- `order` (int): at one tick, stops (0) before starts (1); stored order inside a class.

**Controller run** (derived, not stored)
- controller (11 or 7), first and last event index, first and last tick, total change.
- Written when |change| >= 16 and last tick - first tick >= one quarter note (ppq ticks).

**Counts per part**: m = all controller events; written = events of written runs plus melodic CC 64 events before the end;
n = m - written. The drop item follows plan step 4.

No stored data changes: songs, projects and MIDI files keep their form.
