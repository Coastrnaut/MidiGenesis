# Research: MG-2288

- Decision: score likelihood, not generate. Rationale: the AC sits on the evaluate output; generating would add new
  music to an evaluation command. Alternative: sample one motif from each model and show both (rejected: it answers a
  different question and needs a seed).
- Decision: order 1 with add-one smoothing. Rationale: one song gives few intervals; higher orders would be mostly
  unseen. Alternative: Witten-Bell back-off (heavier, no gain at this size).
- Decision: leave-the-motif-out project model. Rationale: a model trained on the motif itself would always favour it.
- Decision: expose the existing corpus instead of copying it. Rationale: one source of the baseline; strategies stay
  byte-identical.
