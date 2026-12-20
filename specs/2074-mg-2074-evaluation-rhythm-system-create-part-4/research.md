# Research: MG-2074

## Route
- Decision: versioned id (`rhythm.accent_alignment_v2`), the ruling's expected route; the in-place route needs a
  zero-change identity run on the v1 400, the fold-0 sample and the lock corpus, which this branch cannot run.

## Source of the grouping
- Decision: song metadata `analysis.grouping` ("3+3+2"), read like `analysis.swing`; applies to bars whose numerator
  equals the sum; else defaults by metre (x/8: threes when x % 3 == 0, else twos with a final three when odd; other
  metres one group per beat).
- Rationale: the score format carries no grouping; MGL and the CHART stay unchanged. Defaults follow common practice for
  compound and asymmetric metres (6/8 = 3+3, 7/8 = 2+2+3).
- Alternatives: inferring grouping from the notes (circular: the accents would define their own strong positions).

## Per-bar metre
- Decision: each onset's bar metre comes from the meter map; group unit = ticksPerBar(bar) / numerator.
- Rationale: the old id's first-bar beat is a known limitation; for a single-metre 4/4 song both agree exactly.
