# Research: MG-703 album motif map

- **Decision**: chance = interval patterns drawn from the song's own interval distribution, the motif's rhythm kept,
  searched by the same detector and counting rule. **Rationale**: the prompt's design; a find counts only when it beats
  what the song's own melodic vocabulary produces by accident (Janssen et al. 2015 on occurrence baselines; Dai et al.
  2020 on repetition being common in popular music). **Alternatives**: uniform random intervals (rejected: ignores the
  song's step-heavy vocabulary and would make chance look too low).
- **Decision**: band from the Poisson-binomial distribution of independent per-song rates, 95% upper end.
  **Rationale**: exact for heterogeneous songs, no extra sampling. **Alternatives**: binomial with the mean rate
  (rejected: wrong when songs differ); permutation of motif labels (rejected: needs many motifs).
- **Decision**: inverted and retrograde through transformed queries of the same detector. **Rationale**: one detector
  library (clarification Q4); the MG-680 type list has no inversion or retrograde. **Alternatives**: extend the
  detector (rejected: changes MG-680 calibrated behaviour).
- **Decision**: fragments do not count as uses. **Rationale**: two-note fragments occur almost everywhere and would
  push every chance rate towards 1. **Alternatives**: count them with a separate band (kept as a reported count only).
- **Decision**: query motif placed after the song end. **Rationale**: the detector treats an exact occurrence at the
  motif's own onset as the source and drops overlapping finds.
