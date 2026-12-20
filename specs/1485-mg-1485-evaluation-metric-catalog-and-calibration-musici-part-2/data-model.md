# Data Model: MG-1485

| Id | Family | Kind | Units | Raw | Normalized | Unknown when |
|----|--------|------|-------|-----|------------|--------------|
| pitch.relative_register_shift_jsd | relative_register | descriptor | JS divergence (bits, 0..1) | mean JSD of relative-band histograms between consecutive sections with pitched notes | raw | fewer than two sections contain pitched notes |
| texture.relative_register_occupancy | relative_register | descriptor | octave bands | sum(o x length) / active time | (raw - 1) / 4 clamped | no pitched note |

- Relative band of a pitched note: (pitch - L) div 12, L = lowest pitched note of the song.
- Metamorphic case: fixture, k in {+1, +7, +12, -12, -5}, values before/after for both ids, verdict invariant (byte-equal
  raw, value, confidence, unknown) or not invariant (clipped case only).
