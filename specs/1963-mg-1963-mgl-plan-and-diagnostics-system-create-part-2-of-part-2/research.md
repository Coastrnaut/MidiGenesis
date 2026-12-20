# Research: MG-1963

- Decision: express an unequal split by repeating the symbol on an equal grid. Rationale: MGL 1 already reads `C C C G`
  as four equal parts; no grammar change. Alternative: a duration form (`C:3 G:1`), a grammar change for its own id.
- Decision: grid = gcd of the boundaries, at most 16 parts. Rationale: smallest exact grid; 16 covers sixteenths in 4/4.
  Alternative: always beats (fails for off-beat changes).
- Decision: merge adjacent same chords in the projection. Rationale: the compiled `C C C G` makes three C events; the
  sounding chord per tick is the same as one C of three beats. Alternative: merge in the compiler (changes every
  plan's chord events, an output change with no musical gain).
