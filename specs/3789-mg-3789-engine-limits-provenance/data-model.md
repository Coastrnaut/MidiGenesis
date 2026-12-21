# Data model

| Entity | Fields | Rules |
|---|---|---|
| Measurement situation | name (`catalogue` or `song`), musical input | fixed input; the same engine, situation and version always give the same limits |
| Measured limits | engine, role, situation, shortest section (1..8 bars or none), narrowest register (semitones or none), fixture register width, reason below each limit | as in MG-636, one set per situation |
| Provenance | situation, key, tempo, meter, chords, first bar, role, register, seed, engine version | one line of text built from the input that was used, not written by hand |

Nothing is stored in projects.
