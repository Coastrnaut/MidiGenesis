# Data model: MG-241

- **Grid**: h = beat / 2; N per bar; S = N x bars <= 8192; sp = register scale pitches (P).
- **Successor model**: states 0..P-1; successors i-2, i-1, i+1, i+2 inside the range (no repeats).
- **Constraints**: allowed[k][s] = chord tone at step k when k mod N = 0, otherwise true; target = tonic pitch class; start = chord tone nearest P / 2 at step 0 (ties: lower).
- **Feasibility**: f[K-1][s] = allowed and target; f[k][s] = allowed[k][s] and some successor in f[k+1]. Error `stochastic.infeasible` when f[0][start] is false.
- **Renewal distributions** (weights for 1, 2, 3, 4 half beats): {4, 3, 2, 1}, {1, 4, 1, 2}, {0, 3, 3, 2}.
- **Correlated walk**: persistence 3/4 (`below(4) < 3`), reflection at 0 and P - 1; start position and direction seeded.
- **Grammar**: S -> A B (3) | C (1); A -> uu (2) | ur (1); B -> dd (2) | rd (1); C -> uddu; R -> ud (1) | rr (1). Anchor clamp(P / 2, 3, P - 5); requires P >= 8.
- **Durations**: chord tones {2, 3, 4} half beats, weights {3, 1, 2}; non-chord tones 1 half beat, attempted with probability 1/3.
- **Errors**: `stochastic.infeasible`, `stochastic.budget`, `stochastic.unknown_strategy`.
