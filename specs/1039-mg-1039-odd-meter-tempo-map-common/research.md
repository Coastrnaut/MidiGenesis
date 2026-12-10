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

## R6 Who reads the changed text
- Finding: `stems.json` and `daw_import_checklist.md` are compared between two exports in `cli.midi_export`
  (tests/cmake/midi_export_test.cmake, repeat identity, no fixed hash), searched for substrings in
  `tests/unit/test_production_midi.cpp` ("4/4" still present), and read by the production oracle, which takes only
  tick, numerator and denominator from meters (extra keys ignored). No pinned hash covers them.
- Decision: the additions need no pin regeneration; the targeted tests are cli.midi_export, the production unit and
  oracle tests and the Studio export tests that read the checklist.
