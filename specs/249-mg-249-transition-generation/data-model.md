# Data model: MG-249

- **Window**: W = `window_bars` (integer 1-4, default 1, W < bars); ws = start of bar bars - W; t1 = span end (boundary); M = window length in half beats (sweep) or quarter beats (ramp, fill).
- **Body (melodic)**: legato line t0 -> ws, notes 1-2 half beats truncated at bar lines and ws, rank steps -1..+1, velocity 80.
- **Pivot**: triads on scale degrees d, d + 2, d + 4 sharing a pitch class with chordPcs(ws - 1) and the arrival chord (context chord at t1, else tonic triad).
- **Thinning**: gaps 2^floor(j / 2) half beats, last truncated.
- **Pickup**: k in {4, 3, 2}, first-k durations sum <= window - h; ranks shifted to end at R + s, s in {-1, +1}.
- **Drum fill**: body 42 every h (velocity 60/80), 36 strong beats (100), 38 other beats (90), all h; window toms[floor(6 j / M)] on every q = beat / 4, velocity 70 + floor(50 j / M).
- **Dropout**: lower layer per beat (velocity 72, lower-half ranks), upper layer half-beat legato (velocity 88, upper-half ranks) only in the body.
- **Sweep**: n = min(M, P) notes, consecutive ranks to the top or bottom, first note (M - n + 1) h.
- **Ramp**: every q, velocity 60 + floor(60 (j + 1) / M), ranks non-decreasing.
- **Errors**: `transition.infeasible`, `transition.budget`, `transition.unknown_strategy`.
