# Research: MG-3622

## R1 Independence
- Decision: write the weight tables out in the audit; never import src/analysis or a product Python scorer.
- Rationale: copying the table would verify the scorer against itself (F15 "avoid verifying the scorer").

## R2 Tolerance
- Decision: 1e-12 absolute.
- Rationale: well above double rounding for sums of about 20 terms, well below the 1e-9 gain floor.

## R3 Recomputed terms
- Decision: seven terms computable from MIDI bytes alone (velocity range, microtiming, syncopation, meter coherence,
  role separation, stepwise ratio, motif recurrence); skip timing terms when the meter changes.
- Alternatives: recompute every term (rejected: harmony and long-form terms need the product's analysis model).

## R4 Industrial table (clarification 2026-12-17)
- Decision: a unit check that the industrial table has 11 units and no zero-weight term.
- Rationale: the table is written out but had no check; an end-to-end industrial audit is not required by F15.
