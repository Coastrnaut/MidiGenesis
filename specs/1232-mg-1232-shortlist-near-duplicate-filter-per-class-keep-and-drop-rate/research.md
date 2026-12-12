# Research: MG-1232

- Decision: the descriptor's pitch-class component is key-relative, so an octave transposition gives distance 0 and a
  +5 transposition changes the pitch-class shingles. Rationale: read from `semantic_diversity.h` (MG-253). The class
  report therefore expects the octave copies dropped and states whatever happens to the +5 copy (likely a filter miss).
  Alternatives considered: making the descriptor transposition-invariant (out of scope; changes MG-253 goldens).
- Decision: one admission routine `shortlistAdmits(descriptor, kept, threshold, &nearest)` shared by `runLabCycle` and the
  class report. Rationale: FR-001; the lab computes descriptors lazily and stops at the shortlist cap, so an incremental
  test (not a batch over all candidates) keeps the cycle's cost and results identical. Alternative: a batch function
  (would compute descriptors for every candidate; rejected for cost).
- Decision: the class report lives in `lab_tool` (test tool). Rationale: the planted set is a fixture, not product
  data (clarification 1).
