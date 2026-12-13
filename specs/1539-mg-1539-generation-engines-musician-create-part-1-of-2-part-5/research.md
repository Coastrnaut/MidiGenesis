# Research: Every lead engine follows the chords

## R1. Default or mode
- Decision: a mode; defaults unchanged.
- Rationale: the built-in catalogue's fingerprints (tests/resources/generated/reference/catalog, engine tests) pin
  every default output; changing 30+ lead engines at once is outside this lane's fixtures and needs a lead decision.

## R2. Engine snap then shared snap
- Decision: switch on an engine's own chord_snap first, then the shared snap.
- Rationale: the engine snap moves whole statements (keeps motifs); the shared snap then fixes the strong beats the
  statement chooser could not, which AC-5 requires.

## R3. Unreachable chord tones
- Decision: keep MG-621's rule (within a fourth, inside the register) and let the check accept exactly those notes.
