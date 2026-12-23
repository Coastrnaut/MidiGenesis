# Data model: MG-4037

## Placed note (builder-internal)

| Field | Rule |
|-------|------|
| early | ticks its own negative `late` moved it ahead of its written step: `-late * 120 / 100` when the builder applies late, else 0; derived copies: the parent's, less a positive `later` shift |
| pattern | the pattern that placed it (derived copies: the parent's) |

A placed note is **early at its section start** when `early > 0`, its sounding time is before the section's first
tick, and its written time (sounding time + early) is at or after it. Such a note uses bar 1 of the section.

## Remark

`chart.note.early_start` (note, song level): `section "S": a note of lane L in bar 1 is pushed before the song's start
by late=N; it starts at the song's start`. Once per section and lane.

## Refusal

`a note of lane L (pattern P) in section "S" starts at tick T, outside its bars 1..N` (the builder's StopIteration).
