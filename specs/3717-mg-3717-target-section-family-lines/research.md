# Research: MG-3717

- **Excerpt vs windowed metric.** Decision: score a cut-out excerpt with the existing metric pass. Rationale: reuses the
  exact song-level scoring; no metric gains a window parameter. Alternative: per-metric windows (touches 100+ metrics).
- **Map in a check.** Decision: the parent's map for both songs. Rationale: MG-3716 already ties the child's sections to
  the parent's; "relative to the parent" compares like with like.
- **Which section.** Decision: lowest V4 family score, earliest on ties, V1's score printed beside it. Alternative: the
  largest drop from V1 (empty when V1 is lower everywhere; rejected).
- **Eligibility.** Decision: song-level status "scored" and score below the rules threshold.
