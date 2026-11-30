# Data model: MG-238

- **Grid**: h = beat / 2; N = steps per bar; step k at t0 + k h, k in 0..S-1, S = N x bars <= 8192.
- **Zones**: halves [low, mid), [mid, high] with mid = low + (high - low) / 2; thirds [low, b1), [b1, b2), [b2, high] with b1 = low + (high - low + 1) / 3, b2 = low + 2 (high - low + 1) / 3. Zone scale pitches = scale pitches of the key inside the zone.
- **Quantiser**: quantise(v, lo, hi, L) = min(L - 1, floor(L (min(max(v, lo), hi) - lo) / (hi - lo))).
- **Systems** (state, fixed parameters, seeded initial condition index i in 0..15):
  - Rössler (x, y, z): a = b = 0.2, c = 5.7; RK4 dt 0.02; transient 500 steps; sample every 10 steps; init (1 + i / 8, 1, 0). Bounds x [-12, 12], z rank [1, 25]; spike: z > 1.
  - Thomas (x, y, z): b = 0.208186; RK4 dt 0.05; transient 400; stride 10; init (0.1 + 0.1 i, -0.2, 0.3). Bounds [-5, 5].
  - Ikeda (x, y): u = 0.9; transient 100; init (0.05 i, 0.1). Bounds x [-0.6, 1.9], y [-2.5, 1.0].
  - Tent p in 1..q-1: q in {11, 13, 19, 23, 25, 27, 29, 31}, p0 in 1..q-1 (seed picks q then p0).
  - Circle lift theta: K = 0.95, Omega in {0.30, 0.38, 0.42, 0.50, 0.58, 0.62}, theta0 = i / 16.
  - Standard (theta, p) on [0, 2 pi)^2: K in {0.6, 0.97, 1.5}, theta0 = 2 pi (i + 0.5) / 16, p0 = 2 pi ((5 i mod 16) + 0.5) / 16.
- **Mappings**: see spec User Story 2; velocities fixed per voice except Ikeda (50 + quantise(y, -2.5, 1.0, 64)).
- **Errors**: `dynamical.infeasible`, `dynamical.budget`, `dynamical.diverged`, `dynamical.unknown_strategy`.
