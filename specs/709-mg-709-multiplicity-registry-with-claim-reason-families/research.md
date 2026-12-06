# Research: MG-709

- **Decision**: registry code in freeze.py. **Rationale**: the runner may import freeze but not stats
  (governance.r6_runner_raw_p_only); the registry is a function of frozen entries. **Alternative**: a new registry
  module (rejected: few-files rule).
- **Decision**: adjustment (Holm, BH) in stats.py, called only by R6-090. **Rationale**: one implementation of each.
- **Decision**: secondaries keyed by prefix. **Rationale**: entries name secondaries in prose only; exploratory
  families never back a reason.
- References: Holm 1979, Scand J Statist 6:65-70 (step-down); Benjamini and Hochberg 1995, JRSS B 57:289-300,
  doi:10.1111/j.2517-6161.1995.tb02031.x (the fifteen-p example, four rejections at q 0.05).
