# Data model: MG-242

- **Grid**: h = beat / 2; N per bar; S = N x bars <= 8192; P = scale positions in the register.
- **Note frequency**: f(m) = 440 x 2^((m - 69) / 12) Hz.
- **Quantized**: {note = floor(m + 1/2), cents = 100 (m - note)} with m = 69 + 12 log2(f / 440); |cents| <= 50.
- **Virtual fundamental**: largest note p0 <= low - 24 with the bar root's pitch class; none -> `spectral.infeasible`.
- **Partial**: {n, frequency = n f0 sqrt(1 + B n^2), note, cents}; admissible when low <= note <= high, |cents| <= 30, first n per note; n <= 64.
- **Fixtures**: stiffness {0.0004, 0.0008, 0.0016}; period pairs {(2,3), (3,4), (3,5), (2,5), (4,5)}; detuning {3, 5, 8} cents; initial phase {0, 1/4, 1/2, 3/4}; modes {1, 2, 3}; ranking prefix 3 .. min(8, |A|); tolerance 30 cents.
- **Velocities**: ranking 40 + round(80 n1 / n); sweep 84 / 70; modal 50 + round(60 |u|); interference 110 / 80 / 72; beats 30 + round(90 |cos(pi phi)|).
- **Errors**: `spectral.infeasible` (bars < 2, span < 12, no fundamental, < 3 harmonic or < 2 stiff admissible partials), `spectral.budget` (> 8192 steps), `spectral.unknown_strategy`.
