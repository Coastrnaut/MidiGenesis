# Research: MG-758

- Decision: the loop's check is the external brief constraint set (R6-007 fields, chord fit, located constraints).
  Rationale: Huang et al. 2023 (doi:10.48550/arXiv.2310.01798) show self-correction without external feedback does not
  help; Madaan et al. 2023 (doi:10.48550/arXiv.2303.17651) iterate with feedback. Alternative rejected: MG-216
  critic findings (median-relative, C06-R4).
- Decision: located repair by `regenerate_phrase` (MG-682). Rationale: MG-682 found a located repair with seed s gives
  the same span notes as a full resample with seed s, and only 2 of 24 songs are seed-sensitive at the extremes, so
  the located arm changes only the span while matching resample inside it. Alternative: resample (kept as an option for
  the E29 ablation).
- Decision: staging through a draft revision + stage checkpoint. Alternative: MG-363 candidate records (need role
  tasks; not loop results).
- Decision: mock requests admitted with a pending-request count, not journaled. Alternative: journal intents (would
  leave fixture attempts pending for the person's decision and move session tasks).
- Decision: seam diagnostics recorded, not gating (no frozen thresholds in MG-756).
