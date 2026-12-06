# Research: MG-708

- **Decision**: TOST as two one-sided tests at alpha 0.05 (Schuirmann 1987, J Pharmacokinet Biopharm 15:657-680);
  equivalent when both reject, which matches a 90% interval inside (-m, m). Outcome labels follow Lakens, Scheel and
  Isager (2018), Adv Methods Pract Psychol Sci 1:259-269 (difference / equivalent / difference but trivially small /
  inconclusive). **Alternatives**: a single non-significant test (rejected: absence of evidence).
- **Decision**: paired location by Wilcoxon signed-rank on shifted differences (Wellek, Testing Statistical Hypotheses
  of Equivalence and Noninferiority, 2nd ed. 2010) plus the exact Hodges-Lehmann interval (Hollander and Wolfe, Walsh
  averages, critical value from the exact signed-rank distribution); both must hold (conservative).
- **Decision**: proportions by Newcombe 90% score intervals (MG-710 functions), the interval-inclusion form of TOST.
- **Decision**: correlations by Fisher z with SE 1/sqrt(n-3) (Pearson) or sqrt((1 + r^2/2)/(n-3)) (Spearman; Bonett
  and Wright 2000, Psychometrika 65:23-28).
- **Decision**: wording guard at paragraph scope; quoted preregistered consequence exempt; the runner records a guard
  failure of its own output as a deviation. **Alternative**: refusing to write the result (rejected: hides the run).
- No published numeric example is typed in; every expected value is computed in the test by enumeration or an
  independent formula.
