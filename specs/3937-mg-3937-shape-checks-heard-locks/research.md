# Research: MG-3937

## D1: one function with the code as a parameter

- **Decision**: `refuseLocked(before, after, code)` with an empty code meaning the code of the check (`locks.refused`).
- **Rationale**: the shared check finds everything that the old comparison finds, because it starts from the same
  `lockViolations`, and adds how locked bars are heard and lost region locks. So nothing that is refused today is let through (FR-003).
- **Alternatives considered**: call the second half of the check beside the old one (two texts for one lock); print
  `locks.refused` for the three commands too (breaks scripts that look for their code).

## D2: how a test reaches the new part only

The old comparison sees notes, events and chords inside the locked bars. A case for the new part must leave these alone:

- tempo: the region lock covers another track than the shaped one. Every track is heard at the new tempo.
- pedal: the only chord starts in bar 1, so the pedal goes down there and up at the end of the song, behind or at the end of the
  locked bars.
- expression: all notes have the same velocity and the strategy changes timing only, so the one value is written in bar 1.
  For pedal and expression the lock protects controllers, not notes, so a changed note is not the reason.

## D3: what stays accepted

`ex_cadence_ritardando` slows the last bar only: a lock on bars 1 to 4 is not reached. A pedal and an expression on one track do not
reach a lock on another.

## D4: harmonize and restyle

`harmonize` changes chords and adds a track, `restyle` changes notes. Neither writes a key, a tempo or a controller, so no input can
show the new part. The verification plants such a change in each command and records the refusal.
