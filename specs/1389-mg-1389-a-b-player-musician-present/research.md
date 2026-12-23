# Research: MG-1389

## R1 Where the wording lives
- Decision: pure functions in mg_core next to the data they describe (PairDecision, AbPair).
- Rationale: FR-007 (the same words outside the window); testable without Qt; the panel stays a thin view.
- Alternatives: wording in the panel (not reusable, needs Qt to test).

## R2 Which side a pick names
- Decision: OrderVerdict.pick is already the true side (A/B); the shown labels stay hidden.
- Rationale: clarification 1; no extra mapping.

## R3 Planted faults
- Decision: the check has `*-planted` modes that run the same oracle on a text made by a "skipped step" stand-in
  (a disagreeing decision rendered as its first order's pick; a label list without the raw/aligned lines) and must
  report the fault; the real text must pass the oracle.
- Rationale: same pattern as MG-1951 (oracle as a function of the output, run on real and on stripped output).

## R4 Screen test robustness
- Decision: the QTest slot compares strings only (label text, accessible name); no size, elide or font check.
- Rationale: batch L lesson (offscreen font widths).
