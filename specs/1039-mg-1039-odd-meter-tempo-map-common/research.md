# Research: MG-1039

## R1 Is the conductor already shared?
- Decision: yes (`stemSmf` copies track 0 of the song; `namePartFile` renames the first track); prove it, do not
  rewrite it. The existing production oracle already compares conductor events with names stripped.

## R2 Leading silence
- Decision: the product writes absolute ticks (no strip); the test proves it with a track silent for bars 1-2.

## R3 stems.json version
- Decision: keep version 2 with an additive `bar` on meters; MG-1040 moves to version 3 with `clips`.
- Alternative: bump now; rejected (two bumps in one group, extra oracle churn).

## R4 Seconds expectation
- Decision: hand-typed microseconds; the oracle `--bars` rounds to the nearest microsecond; tolerance 1 us.

## R5 Host behavior
- Decision: documented in the checklist as pending human validation (planning note; R8F12-AC03 negative).
