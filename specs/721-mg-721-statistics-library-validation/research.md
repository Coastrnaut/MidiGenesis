# Research: Statistics library validation (MG-721)

- Decision: Student t CDF via the regularized incomplete beta (Lentz continued fraction, Press et al. Numerical
  Recipes 6.4). Rationale: standard library only; accurate to well below 1e-10. Alternatives: numerical integration
  of the density (used in the reference script instead, so the two are independent).
- Decision: exact bootstrap distributions as references. Rationale: removes Monte Carlo error from the reference;
  the package's own Monte Carlo error is what the 0.01 tolerance covers (Efron and Tibshirani 1993, ch. 13).
  Alternatives: comparing limits to a second Monte Carlo run (two noisy numbers, weak test).
- Decision: Fisher exact two-sided p sums the tables no more likely than the observed one (relative tolerance
  1 + 1e-7), as R's fisher.test. Published value: Fisher (1935) tea tasting, table [[3,1],[1,3]], one-sided
  p = 17/70, two-sided p = 34/70.
- Decision: paired t reference: Student (1908) sleep data (Cushny and Peebles), differences of the two drugs on ten
  patients, t = 4.0621, df = 9, two-sided p = 0.002833 (as reproduced in R `t.test(..., paired = TRUE)`).
- Decision: coverage threshold 0.93 with 1,000 replications: Monte Carlo SE about 0.007 at 0.95, so a well
  calibrated method falls below 0.93 with probability under 0.3%. Cluster bootstrap undercoverage at small k is
  documented (Field and Welsh 2007, doi:10.1111/j.1467-9868.2007.00593.x).
- Decision: Cohen's kappa (Cohen 1960, doi:10.1177/001316446002000104) as (po - pe) / (1 - pe), undefined when
  pe = 1.
