# Research: MG-4875

## R1 Cause
- Decision: test fault. The watcher counts changes between two looks; under load fewer are seen, so fixed points 1..12
  either all kill before the store or after the end. Evidence: the Mac's counts (8 copies 0 of 40 red, 24 copies 7 of 120,
  48 copies 13 of 192), every red copy failing only the "no killed start had stored its run" check, the same text in the
  Windows and Linux reds.
- Alternatives: a product hook that pauses after the store (needs a product change and an MG id; rejected for a test
  fault); a longer watcher period (moves the problem).

## R2 Bound
- Decision: at most 40 extra starts at 3..6 (where the store falls under load). The Mac needed at most 6.
