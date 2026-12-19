# Research: MG-1472

## R1 Analysis source
- Decision: `gen::estimateBarChords` per bar (one bar at a time, key in force at that bar), with the bar's own
  sounding check deciding "no chord data" (that function repeats the previous chord over silent bars, which the overlay
  must not show as an analysis).
- Alternatives: a new chord estimator: rejected (the spec adds presentation only).

## R2 Provenance mark
- Decision: `ChordEvent::estimated` (MG-1602) decides authored vs inferred for chord-track chords; analysed chords and
  chosen analysed chords are inferred.

## R3 Spelling rules
- Decision: key-signature rule = `spellPitchClass(root, keyPrefersFlats(tonic, scale))`; scale-degree rule = the letter
  of the roman numeral's degree counted from the tonic's letter, with the accidental that reaches the root; chosen =
  scale degree unless it needs a double accidental. Rationale: functional spelling is the musician's expectation (bVI
  in C is A-flat).

## R4 Tooltip
- Decision: `metricCardText(findMetricSpec("harmony.chord_tone_ratio")->card)`, unchanged (MG-730 card text).

## R5 Surface
- Decision: core view model and text; studio drawing later.
