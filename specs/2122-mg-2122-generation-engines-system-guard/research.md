# Research: MG-2122 bass guard

## R1 Bass line measure
- Decision: lowest note per onset inside the region, sorted by start (mirror of the melody's highest note per onset).
- Rationale: the bass line of a track holding chords is its lowest voice; one value per onset makes counts comparable
  before and after.
- Alternatives: all notes (double counts chord notes); highest note (wrong voice for bass).

## R2 Collapse definition
- Decision: alarm when the region keeps under half its notes, or plays one distinct pitch over at least 4 notes while
  the original line had at least 2 distinct pitches.
- Rationale: covers both degenerate outcomes in the source unit (thinning and pitch collapse); a pedal bass that was
  already one pitch is not a collapse; 4 notes avoids flagging a one-bar fill.
- Alternatives: pitch-class entropy floor (harder to explain, no calibrated band); range in semitones (a one-octave
  bass on one pitch class would pass).

## R3 Winner keeps half
- Decision: a hard band `bass_note_floor` (ratio < 0.5 rejects, code `evolve.guard.bass_note_ratio`), so no stored
  version is below half.
- Rationale: an alarm alone cannot guarantee the winner; rejection matches how MG-622 hard bands keep winners clean.
- Alternatives: demote alarmed versions in the ranking (no guarantee when all versions collapse).

## R4 Response compatibility
- Decision: the guards block keeps its five melody bands and version; only its note text names the bass guard. Bass
  findings appear as version codes. Guards off skips the step.
- Rationale: `core.melody_guards` pins the five bands and the guards-off digests.
