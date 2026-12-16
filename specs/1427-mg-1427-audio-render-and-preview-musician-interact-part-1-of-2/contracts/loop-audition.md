# Contract: loop audition

Functions:

- `planLoopPasses(region, passes)`: 1 to 64 passes, else `transport.loop_passes`.
- `transposedAudition(song, region, semitones)`: -24 to 24, else `transport.loop_transpose`; a note outside 0 to 127 gives
  `transport.loop_transpose_range` with track name, bar and note number. The song is read only.

Command: `midigenesis render FILE --out FILE.wav --loop-bars A-B [--lead-in N] [--lead-out N] [--passes N] [--transpose N]`

Defaults: lead-in 1, lead-out 0, passes 2, transpose 0.

```text
loop pass 1: 2.000-8.000 s
loop pass 2: 4.000-8.000 s
wrote FILE.wav seconds=10 peak_dbfs=-6 clipped=0 instruments=midigenesis-osc-v1 transpose=3
```

| Refusal | Exit |
|---|---|
| a loop option without `--loop-bars`; a value that is no whole number; `--loop-bars` together with `--ab` | 2 |
| bars, lead, passes or shift outside the limits; a note outside the MIDI range | 5 |
| audition longer than 30 minutes; file cannot be written | 6 |
