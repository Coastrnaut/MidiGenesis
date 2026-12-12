# Data model: MG-1261

- LabCandidate: + `sample` (0 = declared defaults, k = k-th sampled set), + `noEffectOf` (id of the sample-0 candidate
  with the same strategy, role, seed and fingerprint; empty when not flagged).
- LabReport: + `noEffect` (number of flagged candidates).
- Rule: flagged iff status valid, sample > 0, a valid sample-0 candidate with the same strategy, role and seed exists
  in the cycle, and fingerprints are equal.
