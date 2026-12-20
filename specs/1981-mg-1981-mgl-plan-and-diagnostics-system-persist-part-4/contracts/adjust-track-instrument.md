# Contract: adjust_track program change and the plan INSTRUMENT (MG-1981)

Amends the MG-159 transaction contract (`adjust_track`):

- `program: P` on a track whose plan INSTRUMENT names a catalogue instrument with program P: INSTRUMENT unchanged.
- `program: P`, plan INSTRUMENT with another program, and a catalogue instrument of the compiled role with program P
  exists: INSTRUMENT becomes that instrument's name (first in catalogue order).
- `program: P`, no such catalogue instrument: INSTRUMENT is removed; ROLE is written as the compiled role's name when the
  track had none.
- No plan INSTRUMENT: nothing added.
- The plan diff lists `/tracks/<i>/instrument` (and `/tracks/<i>/role` when written); undo restores both.
