# Research: MG-259 Interval descriptors

| Requested | Baseline | Decision |
|---|---|---|
| interval entropy | `melody.interval_entropy` (zero-order, |iv|) | not duplicated; add first-order `interval.transition_entropy` H(iv_next given iv) on directed intervals |
| mean absolute interval | absent | `interval.mean_abs` (semitones) |
| leap ratio | absent (`stepwise_ratio` is steps/moves) | `interval.leap_ratio` (|iv| >= 5 over all intervals) |
| direction reversals | `melody.contour_variety` (adjacent sign changes; repeats break adjacency; denominator all intervals) | `interval.contour_reversal_rate` on the zero-compressed contour, denominator moves-1; declared high-overlap and shown to diverge on repeated-note melodies |
| repeated interval n-gram | `melody.motif_recurrence` (share of recurring 4-grams) | `interval.longest_repeat` (longest non-overlapping repeated interval sequence) |
| leap recovery | `melody.leap_recovery` (immediate contrary step; 1.0 when no leaps) | not duplicated; add `interval.gap_fill` (half-gap filled within 3 intervals; unknown without leaps) |

Decisions:
- Monophonic policy identical to baseline (Lead, else highest-mean pitched track; top note per onset) so new and old melody metrics describe the same line.
- Leap threshold 5 semitones; clamp +/-12 for transition entropy (25 bins, normalized by log2 25).
- Repeat search: DP over suffix pairs with non-overlap constraint L <= j - i; bound 4096 intervals (16.7M cell updates worst case). Oracle uses binary search on L with first-occurrence hashing (monotone property: a length-L repeat implies a length L-1 repeat).
- Sources: gap-fill/post-skip reversal expectation in music cognition literature (Meyer 1956; von Hippel & Huron 2000), MusPy/jSymbolic interval features (R04-R06) for vocabulary; independent formulation.
