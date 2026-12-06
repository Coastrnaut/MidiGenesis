# Data model: MG-809 (E52)

- **Passage**: id, kind (key, contradiction), class (K1-K6 or contradiction case), length (2, 4, 8 bars), variant
  (seed cluster), cell, acceptable keys, construction key, notes key and chord-map key (contradictions), input file
  (MGL or SMF).
- **Estimate** per (passage, estimator): key {tonic_pc, mode} or null, tied keys, status (scored, refused, excluded).
- **Score**: correct (section 12), tonic correct, partial credit (exact 1, fifth 0.5, relative 0.3, parallel 0.2, else
  0), chord-following (contradictions: key equals the chord-map key and not the notes key).
- **Result** (result.json via the runner): outcome, reason, primary {metric, estimate, interval, interval_bootstrap,
  p_raw, mde, n, k}, secondaries [{id, p_raw, ...}], secondary {accuracy, partial_credit, chord_following, kappa,
  shipped_clear, length_curve, baseline}, coverage, achieved.
