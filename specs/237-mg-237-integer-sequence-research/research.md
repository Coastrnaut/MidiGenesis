# Research: MG-237 Integer sequence research

All six sequences are computed by original code from their mathematical definitions. OEIS entries are cited by
A-number for identification only. OEIS content is licensed CC BY-SA 4.0 (register S064, OEIS End-User License
Agreement); to stay compatible with the MIT distribution, no OEIS text, table or b-file is copied or bundled, and the
short test prefixes were written from the definitions (and are re-derived by independent code in the same test).

## Sources (register `docs/research/source-register.md`, feature map row MG-237: S021, S058, S064)

- **S064** OEIS End-User License Agreement (official page): CC BY-SA 4.0 with attribution. Decision (register): no
  OEIS data bundled, sequences computed by own code, A-numbers as attributed references. Followed here.
- **S021** Toussaint (2005) (abstract): onset sets on a grid; used for the van der Corput fill and Beatty hocket as
  onset-set constructions. **S058** Cohn (1992) (bibliographic): complementary/rotated onset sets as a generic idea.
- Definitions used (standard mathematics, public domain facts; A-numbers for identification):
  - Prime gaps g(k) = p(k+1) - p(k) (OEIS A001223).
  - Golomb's sequence: a(1) = 1, a(n) = 1 + a(n - a(a(n-1))); a(n) is the number of times n occurs (OEIS A001462).
  - Van der Corput radical inverse in base b (van der Corput 1935): digits of n mirrored about the radix point.
  - Beatty sequences floor(n alpha) for irrational alpha > 1; Rayleigh's theorem: with 1/alpha + 1/beta = 1 the two
    sequences partition the positive integers (alpha = sqrt 2: OEIS A001951; alpha = phi: OEIS A000201).
  - Stern's diatomic sequence s(0) = 0, s(1) = 1, s(2n) = s(n), s(2n+1) = s(n) + s(n+1) (OEIS A002487); consecutive
    pairs s(n)/s(n+1) enumerate every positive rational once in lowest terms (Calkin-Wilf), which is why every bar's
    p:q pair is coprime.
  - Rudin-Shapiro: r(n) = (-1)^(number of overlapping "11" blocks in binary n) (OEIS A020985); its partial sums grow
    like sqrt(n), i.e. the walk is balanced (stated as a known property, not re-proved here).

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Prime-gap rhythm | Gaps are small, mostly even, irregular but bounded IOIs: an aperiodic yet repetitive rhythm | Cap at 8 half beats; chord-tone cycle for pitch |
| Golomb staircase | Self-describing growth: each value repeats as often as the sequence says, giving a slowly lengthening staircase | Value-to-scale-index mapping and wrap at the register top |
| Van der Corput fill | Low-discrepancy order fills a bar evenly at every density: musically a bar that thickens without clustering | Growth rate r, base 2/3 |
| Beatty hocket | Rayleigh partition gives two voices that never collide and never leave a gap, non-periodic | Which voice gets which sequence; chord-tone cycles |
| Stern-Brocot polyrhythm | Successive coprime p:q cross-rhythms (2:3, 3:2, 1:3 ...) | Cap 6 for grid divisibility; seeded starting point |
| Rudin-Shapiro walk | Balanced +/-1 steps keep the line near its centre with sqrt(n) drift | Modular wrap within the register produces occasional large leaps |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Decisions

1. Exact integer arithmetic for Beatty sequences (integer square roots), so results are platform-independent.
2. One musical dimension per sequence (rhythm, pitch staircase, onset fill, voice partition, cross-rhythm, contour)
   so each is recoverable from notes by an exact property; existing sequence strategies use the same sequences for
   different dimensions (prime_degrees: pitch; golomb_durations: durations; van_der_corput_melody: pitch;
   stern_diatomic_melody: pitch; rudin_shapiro_accents: velocity) and are separated by the matrix test.
3. Bounded: grid of half beats, at most two notes per step, register-limited pitches, sequences evaluated for at most
   a few thousand terms.

## Provenance and licence

Original implementation, MIT; no code or data copied; OEIS not accessed at runtime (no network).
