# Data model: MG-245

- **Grid**: h = beat / 2; N per bar; K = bars >= 4; K x N <= 8192; P ranks.
- **Target**: {density, dynamics, register} in [0, 1]; energy = mean.
- **Realisation**: onsets clamp(round(t_D N), 1, N) at slot floor(j N / k); velocity 40 + round(80 t_V); highest rank round(t_R (P - 1)); other ranks uniform in [max(0, top - 4), top]; legato within the bar.
- **Bar energy (read)**: E = (onsets / N + (velocity - 40) / 80 + top / (P - 1)) / 3; bound (1 / N + 1 / 160 + 1 / (2 (P - 1))) / 3.
- **Curves** (x_b = (b + 1/2) / K): piecewise {0, 1/3, 2/3, 1} x levels {0.2, 0.4, 0.6, 0.8}; staging S in {3, 4}, density (floor(b S / K) + 1) / S, dynamics = register = 0.5; delayed climax x_p in {0.75, 0.8, 0.85}, (0, 0.2) -> (x_p, 1.0) -> (1, 0.3); multiple climaxes m in {2, 3}, max(0.3, max_i(0.8 + 0.2 i / (m - 1) - m |x - (i + 1/2) / m|)); release x_r in {0.25, 0.4, 0.5}, (0, 0.9) -> (x_r, 0.9) -> (1, 0.1).
- **Errors**: `energy.infeasible` (bars < 4, span < 12), `energy.budget` (> 8192 steps), `energy.unknown_strategy`.
