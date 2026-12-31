# Research: MG-5322

## D1 Where the wrong number comes from

- **Finding**: `compiler.cpp` writes "3" when a rule of sound rules 3 changed a velocity, else "2" when a rule of 2 was at work.
  `storedCompile` in `replay.cpp` only asks whether a mark is there. MG-3833 taught `studio reproduce` the "3", not this reader.
- **Decision**: one function reads the mark for both.
- **Alternatives**: repair the one line only. Rejected: two readers of one mark is how the fault arose.

## D2 An unknown mark

- **Decision**: rules 2, as today in both readers.
- **Rationale**: a later build may write "4". This build cannot replay it exactly, and the report then says `differs`, which is
  true for this build. A new state would change the report's format.

## D3 Which plan shows the fault

- **Decision**: a section with `ENERGY 0.6; TENSION 0.9`. Rules 2 lets TENSION change the velocities, rules 3 does not. The
  tests first check that the song carries the mark "3" and that rules 2 gives another file, so they cannot pass emptily.
- For rules 1 against 2: an arpeggio in A minor without HARMONY. Rules 1 plays the major third, rules 2 the minor third.

## D4 How a real change is planted

- **Decision**: store the unchanged plan together with a score in which one note of one part is a semitone higher, as the
  existing mode `difference` does. The version before it is unchanged and also made with rules 3: with the fault, the report
  names that earlier version.

## D5 Stored material

- No golden song or fixture is replayed through `storedCompile` with a "3": the fixture archive `takes-01.mgarchive` holds a plan
  without TENSION. So no recorded hash can move.
