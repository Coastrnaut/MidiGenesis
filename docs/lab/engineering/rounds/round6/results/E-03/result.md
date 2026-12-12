# Result E03 (registered run)

- Entry sha256: `af5c7f5c92d806ceb0d8f7f033147dfd9f18c5c483f91d9f88ad538deec1a14b`
- Evidence weight: contrast; claim family: C16-R1; moves: C16-R1
- Support predicate: holm_p < 0.05 and median_rho > 0.9 for every parameter (intersection-union p)
- Outcome: null (support predicate evaluated on the raw p; Holm is applied once in R6-090)
- Primary metric: per-song Spearman rho between set and measured parameter value; smallest per-parameter median
- Estimate: 0.993002
- Interval: [0.990444, 0.996567] (percentile bootstrap of the median over songs)
- Raw p: 0.000573277 (exact Wilcoxon signed-rank of rho - 0.9, largest of 5 (intersection-union), one-sided (greater))
- MDE at the achieved n: 0.727539 d (standardised shift of rho - 0.9 per parameter, power 0.8 jointly) (n = 24)
- Equivalence margin: not declared (the result is never labelled equivalent)

Back to the paper: "Parameters whose rho is not distinguished above 0.9 are listed as weakly controlled; claim limited."

Exclusions: 0 (attempts.jsonl). Deviations: deviations.md.
