# Research: MG-3643

## R1 Metric definitions (what CHART measures)
- Decision: measure `melody.motif_recurrence` and `melody.interval_entropy` from `analysis::computeMetrics` on a
  one-track composition whose lead is the lane's top line, as `chart_analysis.cpp` `leadRows` does.
- Rationale: identical engine code to CHART's lead terms; recurrence counts signed semitone 4-grams, entropy bins
  min(12,|iv|) over 13 bins / log2(13).
- Alternatives: re-implementing the metrics in the test (rejected: could drift from CHART).

## R2 Why exact transposition where possible
- Decision: exact transposition when in key, else tonal.
- Rationale: recurrence counts exact signed semitone 4-grams; a purely tonal sequence changes some semitone sizes and
  loses matches, while a purely real sequence leaves the key. Choosing per statement keeps both AC-1 and AC-2.
- Alternatives: chromatic real sequence (rejected: out of key); tonal only (lower recurrence); existing
  `motif_sequence_up/down` (tonal only, motif not variety-constrained).

## R3 Variety safety
- Decision: the cell has exactly `variety` (3..4) distinct absolute interval sizes and no zero interval; links between
  statements vary with the sequence step, adding further sizes.
- Rationale: a window built from at least 4 to 6 interval classes has entropy near log2(4..6)/log2(13) = 0.54..0.70,
  close to typical lead values, so replacing a window cannot collapse the histogram (the failure mode of earlier passes,
  23 of 23 entropy drops).

## R4 Where the operator applies
- Decision: a catalogue engine; windows of existing lanes are replaced through the existing paths (MGL ENGINE cells,
  generator apply). The dev test splices the window directly.
- Alternatives: a new edit/morph policy (rejected: new public contract beyond the scope line).

## R5 Fixtures
- Decision: three synthetic leads written for this feature as text note lists (start, duration, pitch, velocity) on
  the catalogue fixture context; research's fixtures go to `tests/catalog/seq_recurrence/research/` and are run as given.
