# Contract: `midigenesis mgl validate PLAN --value-ranges` (MG-4184 additions)

Standard output, in order:

1. One line per number with same-note neighbours (as today); for a REGISTER:
   `track T REGISTER L..H moved by semitones 0: the same notes from A to B (13 values tried)` (A <= 0 <= B, A < B).
2. `value ranges: N of M numbers have neighbours with the same notes[; K numbers were not tried]` (as today; M now counts a
   REGISTER per track).
3. New, last: `not tried: CC, CHANNEL, ENGINE, FOLLOW, HARMONY, INSTRUMENT, KEY, METER, MUTE, PICKUP, PPQ, PROGRAM, ROLE,
   SECTIONS, TEMPO, THEME, TYPE, VELOCITY`.

Exit codes unchanged (0; the generation code when the plan does not compile, with no line 3). Nothing is written.
