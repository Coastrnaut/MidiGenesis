# Research: MG-1261

- Decision: compare within the same seed only. Rationale: for seed-limited strategies (MG-253) different seeds can
  legitimately coincide; the question is whether the sampled parameter changed anything. Alternative: any earlier
  candidate with the same fingerprint (would mix seed and parameter effects).
- Decision: keep flagged candidates valid and ranked. Rationale: removing them changes ranks and promotion candidates
  of committed cycles. Alternative: drop them from ranking (rejected; changes c03's shortlist).
- Finding: in the committed c03 report, -000/-002 share f9413db5... (seed 1) and -001/-003 share bbcb78bb... (seed 2):
  `drums_ambient_pulse` energy 0.6998 vs 0.7 has no effect.
