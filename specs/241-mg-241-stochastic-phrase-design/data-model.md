# Data model: MG-241

The constrained first-order line (`sp_constrained_first_order`) and its successor-model helpers were withdrawn on 2026-11-30 by owner decision; the feature delivers four strategies.

- **Grid**: h = beat / 2; N per bar; S = N x bars <= 8192; sp = register scale pitches (P).
- **Renewal distributions** (weights for 1, 2, 3, 4 half beats): {4, 3, 2, 1}, {1, 4, 1, 2}, {0, 3, 3, 2}.
- **Correlated walk**: persistence 3/4 (`below(4) < 3`), reflection at 0 and P - 1; start position and direction seeded.
- **Grammar**: S -> A B (3) | C (1); A -> uu (2) | ur (1); B -> dd (2) | rd (1); C -> uddu; R -> ud (1) | rr (1). Anchor clamp(P / 2, 3, P - 5); requires P >= 8.
- **Durations**: chord tones {2, 3, 4} half beats, weights {3, 1, 2}; non-chord tones 1 half beat, attempted with probability 1/3.
- **Errors**: `stochastic.infeasible`, `stochastic.budget`, `stochastic.unknown_strategy`.
