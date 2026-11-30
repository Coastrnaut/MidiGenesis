# Data model: MG-237

- **Grid**: h = beat / 2; N = steps per bar; step k at t0 + k h; lattice bar / lcm(60, N) for all onsets (polyrhythm onsets use bar / p).
- **Zones**: mid = low + floor((high - low) / 2); lower [low, mid), upper [mid, high].
- **Sequences** (n ranges used): prime gaps g(k), k >= 0 (from 3 - 2); Golomb a(n), n >= 1; van der Corput v_b(n) = num / den, n >= 0, b in {2, 3}; Beatty B_alpha(n), n >= 1; Stern s(n), n >= 0; Rudin-Shapiro r(n) in {-1, +1}, n >= 0.
- **Seeded parameters**: prime start < 32; Golomb n0 in 1..16; vdC base in {2, 3}, rate r in {1, 2}; Beatty alpha in {sqrt 2, phi}; Stern-Brocot start position in the list of pairs with both terms <= 6 (n < 64), walked cyclically; Rudin-Shapiro n0 < 64.
- **Errors**: `integer_sequence.infeasible`, `integer_sequence.unknown_strategy`.
