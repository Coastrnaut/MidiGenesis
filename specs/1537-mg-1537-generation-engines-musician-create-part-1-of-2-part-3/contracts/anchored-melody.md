# Contract: search::anchoredMelody

`Result<std::vector<Note>> anchoredMelody(const StrategyInput& in, const std::vector<MelodyAnchor>& anchors, int maxLeap, RandomStream& rng)`

- Validation order: `melody.anchor_invalid` (duration <= 0, velocity outside 1-127, maxLeap < 0),
  `melody.anchor_out_of_range` (pitch outside [low, high], or the span outside the bars), `melody.anchor_overlap`.
- Cells: the MG-222 beat grid (one cell per beat; strong beats chord tones, others scale pitches inside the register;
  no tonic ending), minus anchor spans; plus one cell per anchor with allowed = {pitch}; sorted by start.
- Solve: `solveMinCost(problem, rng, 0.5)`; if no solution, the same with every free cell allowed the scale; if still
  none, `melody.anchor_infeasible` naming the leap limit.
- Result: one note per cell in time order; anchor notes carry the anchor's velocity.
