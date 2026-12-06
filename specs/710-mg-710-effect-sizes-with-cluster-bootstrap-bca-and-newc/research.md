# Research: MG-710

- **Decision**: unpaired risk difference by Newcombe's hybrid score interval (method 10). **Rationale**: good coverage
  at small n; built from the package's Wilson limits. **Source**: Newcombe RG (1998) Interval estimation for the
  difference between independent proportions: comparison of eleven methods. Stat Med 17:873-890,
  doi:10.1002/(SICI)1097-0258(19980430)17:8<873::AID-SIM779>3.0.CO;2-I, Table II method 10: 56/70-48/80 ->
  0.0524, 0.3339; 9/10-3/10 -> 0.1705, 0.8090; 6/7-2/7 -> 0.0582, 0.8062; 5/56-0/29 -> -0.0381, 0.1926 (four
  decimals). **Alternatives**: Wald (poor coverage), Miettinen-Nurminen (iterative, no gain here).
- **Decision**: paired risk difference by Newcombe's paired score method 10 with plain phi. **Source**: Newcombe RG
  (1998) Improved confidence intervals for the difference between binomial proportions based on paired data. Stat Med
  17:2635-2650. **Check**: hand computation from the published formula in the test (no published table value is
  typed in). **Alternatives**: Wald paired, Tango score (iterative).
- **Decision**: McNemar conditional odds ratio b/c with the Clopper-Pearson interval of b/(b+c) mapped by p/(1-p)
  (Breslow and Day 1980, conditional matched-pair analysis). **Check**: the bounds solve the binomial tail equations
  (alpha/2 each) by the definition in the test.
- **Decision**: ICC(1) from one-way random-effects ANOVA, n0 for unbalanced groups. **Source**: Shrout PE, Fleiss JL
  (1979) Intraclass correlations: uses in assessing rater reliability. Psychol Bull 86:420-428,
  doi:10.1037/0033-2909.86.2.420: six targets x four judges, ICC(1,1) = .17. Negative estimates reported as computed.
- **Decision**: Hodges-Lehmann: median of Walsh averages (paired) and of pairwise differences (two-sample), Hollander
  and Wolfe, Nonparametric Statistical Methods. **Check**: brute force in the test.
- **Decision**: cluster bootstrap two-stage (clusters, then units within; Davison and Hinkley 1997, section 3.8);
  percentile intervals with quantile7. BCa (Efron 1987, doi:10.1080/01621459.1987.10478410) with jackknife
  acceleration over units (clusters when clustered), sensitivity only.
- **Decision**: one draw routine `_draw` keeps the existing draw order, so the C++ parity stays bit-identical.
