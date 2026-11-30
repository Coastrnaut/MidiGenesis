# Data model: MG-243

- **Grid**: h = beat / 2; N per bar (>= 3); S = N x bars <= 8192; P ranks; mid = floor((P - 1) / 2).
- **Additive**: L in {4, 5, 6}; cell ranks in [max(0, mid - 3), min(P - 1, mid + 3)]; stage k = cell[0..k-1] x 2 (kAdditiveRepeats); velocity 92 first note of each repetition, else 76.
- **Subtractive**: cell of N ranks (same band); removal order = shuffled 0..N-1; bar b sounds slots not in order[0 .. (b mod N) - 1]; velocity 80; duration h.
- **Phase**: cell of N even ranks; offset d(b) = floor(b / 2) mod N; cycle 2N bars; voice A velocity 88; voice B rank cell + 1, velocity 70; drift onsets bar + floor(j len / (N + 1)), j = 0..N.
- **Permutation**: parts {1, 2} + draws 1..min(3, R), sorted; next lexicographic permutation per bar (wrap); cell ranks per part; velocity 90 / 74; legato.
- **Accumulation**: J = min(3, floor((P - 1) / 2) - 1); cell ranks in [0, P - 1 - 2J]; layers n_b = min(1 + b, J + 1) at +2i ranks; velocity 84 base / 66 layers.
- **Errors**: `minimalism.infeasible` (bars < 2, span < 12, N < 3), `minimalism.budget` (> 8192 steps), `minimalism.unknown_strategy`.
