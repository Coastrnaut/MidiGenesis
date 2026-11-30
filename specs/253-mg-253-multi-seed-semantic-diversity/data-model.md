# Data model: MG-253

- **SeedPolicy**: `open` (default; seeds must give >= 4 semantic classes of 8, mean distance >= 0.25), `limited`
  (seeded choice among few options or non-semantic detail by design; >= 2 distinct outputs, must not meet the open rule; reason required), `independent` (deterministic in the
  seed; all 8 fingerprints equal; reason required).
- **StrategyInfo** (+): `seedPolicy`, `seedPolicyReason`.
- **SemanticDescriptor**: sorted unique 64-bit shingle hashes.
- **SeedProfile** (report row): id, policy, classes, min/mean pairwise distance, fingerprint-distinct count.
- **PairDistance**: (a, b, seed-set distance); 25 smallest reported.
- **CoverageCell**: strategy x context -> valid / refusal / empty counts over 8 seeds; unstable flag.
