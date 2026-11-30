# Data model: MG-239

- **Grid**: h = beat / 2; N = positions per bar (8, 6, 12); step k at t0 + k h; S = N x bars <= 8192.
- **Gray-Scott ring** (N cells): u, v in [0, 4096] integers; update per spec Clarifications Q1; 20 updates per bar; threshold 512; reseed when max v < 256; seed c0 in 0..N-1.
- **Excitable ring** (P = scale pitches of the register): states 0..4; pacemaker c0 in 0..P-1; period Tp = ceil(P / 2) + {0, 1, 2}.
- **Reversible ring** (N cells): bits; rule r in {30, 90, 110, 150}; x(-1) = 0; x(0): each bit drawn 0 or 1 from the seeded stream; an all-zero draw is replaced by cell 0 live.
- **Cyclic ring** (N cells): states 0..n-1, n in {3, 4, 5}; seeded random initial states.
- **Coupled oscillators**: 3 integer phases in 0..N-1 (seeded), period N, coupling e in {1, 2}.
- **Zones**: thirds [low, b1), [b1, b2), [b2, high].
- **Errors**: `automata.infeasible`, `automata.budget`, `automata.unknown_strategy`.
