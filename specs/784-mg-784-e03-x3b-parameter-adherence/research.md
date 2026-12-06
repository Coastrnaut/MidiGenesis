# Research: MG-784 E03

- **Decision**: realise through `studio export --input <mgl> --format mid --out <dir> --seed S`.
  **Rationale**: an offline, catalogued studio command that compiles an MGL plan with a seed (checked on the main Release
  build 2026-12-06: seeds 1 and 2 give different files, same seed is reproducible). **Alternatives**: `studio metrics
  --mgl --seeds` (registered metrics only, no direct swing or velocity counterpart); `lab plant` (planted transforms,
  not parameters).
- **Decision**: set parameters by editing the plan: density = track `DENSITY`, energy = section `ENERGY`, TENSION =
  section `TENSION`, velocity = `PARAM velocity` on drum tracks (MG-653), swing = `PARAM swing` of a probe track with
  the catalogue engine `groove_swing_riff`. **Rationale**: these are the settable surfaces of the product (docs/mgl/
  grammar.md, generator catalog); no fixture song has a swing carrier and 7 of 24 have no drum track, so a probe track
  carries the parameter there (stated in the result). **Alternatives**: dropping songs without a carrier (n below 24,
  a deviation from the entry).
- **Decision**: measured counterparts: density -> note count; energy -> mean note velocity; velocity -> mean velocity of
  drum-channel notes; swing -> mean beat fraction of off-beat onsets on the probe track; TENSION -> the realised tension
  index of MG-673 FR-003 computed over the 33 grid points instead of sections. **Rationale**: each is the quantity the
  product documents the parameter to move. **Alternatives**: registered metrics (indirect).
- **Decision**: secondary permutation test = stats.permutation_test (validated sign-flip test) on the per-song rho.
  **Rationale**: under the shuffled-pairing null rho is symmetric about 0 per song; the validated method tests exactly
  that symmetry over songs. **Alternatives**: a per-song shuffle (an unvalidated method).
- **Decision**: interaction coefficient = OLS coefficient of the product term in coded units (-1, 0, 1) on mean note
  velocity, per song, = (y(1,1) - y(1,0) - y(0,1) + y(0,0)) / 4 with T, E at 0 and 1; median over songs with a
  percentile bootstrap interval; no p. **Rationale**: both TENSION and ENERGY act on dynamics.
- **Decision**: MDE = `stats.mde` of `power_wilcoxon(n, d)['power'] ** 5` (checked: n = 24 gives 0.73, the entry
  states 0.74). **Rationale**: the intersection-union MDE of the entry under independence.
