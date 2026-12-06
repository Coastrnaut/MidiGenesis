# Data model: E57

- **Realisation row** (realisations.json): id, arm, kind (llm | stand_in | random), provider, prompt, seed, status
  (accepted | failed | refused | excluded | not_accepted | ran), realised {key, tempo, metre}, parsed {key, genre}
  (stand-ins), verdicts {tempo, key, metre, genre}, key_miss (stand-ins: hyphenated_accidental | bare_tonic | mode |
  other).
- **Comparison row** (comparisons.json): provider, arm, against, seed, n, itt {arm_met, against_met, arm_interval,
  against_interval, b, c, b_interval, c_interval}, per_protocol {same, n}.
- **Controls** (controls.json): shuffled {derangement: {prompt: target}, arms: {arm: {plans, mean_difference, positive,
  zero, negative}}}, random {seed: {kept, attempts, attributes: {field: {met, judged, rate}}}}.
- **X8 row** (x8.json): statement, x8, observed, decisive, agrees, cause.
