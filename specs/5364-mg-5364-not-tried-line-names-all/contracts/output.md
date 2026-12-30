# Contract: output of `midigenesis mgl validate PLAN --value-ranges`

Last line, for a plan without a PARAM that its engine doesn't have (one line, broken here for reading):

```text
not tried: ANCHOR, ARRANGE, CC, CHANNEL, CHANNELS, CUE, DRUM_MAP, ENDING, ENGINE, FOLLOW, GENRE, HARMONY, INSTRUMENT, INTENSITY,
KEY, KEY_CHANGE, MAX_LEAP, METER, MUTE, PICKUP, POLYPHONY, PPQ, PROGRAM, ROLE, SCALE, SECTIONS, STYLE, TEMPO, THEME, TUNING, TYPE,
VELOCITY
```

With `PARAM density_mode`: `..., METER, MUTE, PARAM density_mode, PICKUP, ...`.

New line in the list of ranges, printed like the others only when a neighbour gives the same notes:

```text
section S ENERGY TO V: the same notes from A to B (N values tried)
```

All other lines and the exit codes are those of MG-4184. Nothing is written.
