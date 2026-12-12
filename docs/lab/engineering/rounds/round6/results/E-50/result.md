# Result E50 (registered run)

- Entry sha256: `ebefe73b7709a2573f7a56e48994086de963e4a819e0f117957398ff5b628d35`
- Evidence weight: contrast; claim family: C05-R3; moves: C05-R3
- Support predicate: holm_p < 0.05 and mean_code_difference(C - B) > 0
- Outcome: support (support predicate evaluated on the raw p; Holm is applied once in R6-090)
- Primary metric: one-turn repair success (no error remains), arm C (hint) minus arm B (locator), mean of code-level differences; mechanical repairer on the mock provider
- Estimate: 0.0361446
- Interval: [0, 0.107171] (cluster_bootstrap_ci (codes, 10,000))
- Raw p: 0.0416207 (cluster_mean_t, one-sided, greater)
- MDE at the achieved n: 0.51 Cohen's d (family level) (n = 83)
- Equivalence margin: not declared (the result is never labelled equivalent)

Back to the paper: "C05-R3 and C06-R1 may say hints and fixes measurably carry repair information for a mechanical repairer, with the difference and interval; model repair stays E58 part 3's descriptive reanalysis."

Exclusions: 0 (attempts.jsonl). Deviations: deviations.md.
