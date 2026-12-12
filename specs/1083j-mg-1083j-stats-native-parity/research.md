# Research: MG-1083j

## R1 Method order
- Decision: FR-001 order: the research "oracle now" rulings (spearman, mann_whitney_auc, cluster_mean_t), then Cliff's
  delta (same pair count as AUC), cohen_kappa ("before first primary use"), then the effect rows printed beside the
  paired and unpaired proportion tests (McNemar odds ratio, unpaired Newcombe difference) and the clustering
  adjustments (design effect, effective n).
- Rationale: the rulings name these as owed now; the effect rows appear in every proportion result the entries report.
- Alternatives: TOST and the permutation test first (rejected: definitions need the product's exact conventions and
  the permutation test is seeded Monte Carlo without exported draws); Kendall (research ruling "no oracle").

## R2 Student t tails
- Decision: regularized incomplete beta I_x(a, b) by the Lentz continued fraction (with the symmetry switch at
  x > (a + 1) / (a + b + 2)), log-gamma via `std::lgamma`; P(T > t) = I_{df/(df+t^2)}(df/2, 1/2) / 2 for t >= 0.
- Rationale: standard textbook route (Abramowitz and Stegun 26.5.8, 26.7.1); accuracy near 1e-14 relative.
- Tolerance: `rel:1e-10` for t-derived p values (declared now), `rel:1e-12` for t, mean and sd, `exact` for df and
  counts. The published Student 1908 case uses `published:4` for p and t as quoted in the MG-721 file.

## R3 Conventions for undefined values
- Decision: null with a `reason` field (oracle Result convention); Spearman/Kendall constant side, AUC with an empty
  group, kappa with pe = 1, t with fewer than 2 clusters or sd = 0, odds ratio with b = c = 0 (estimate) or c = 0
  (estimate and upper bound infinite -> null), risk difference with an empty arm.
- Rationale: matches the product/stats.py JSON null; parity compares null to null only.

## R4 Odds ratio interval
- Decision: conditional exact: Clopper-Pearson (b of b + c) limits pL, pU mapped by p / (1 - p) (Agresti 2013 §11.1;
  Breslow and Day 1980); uses the oracle's own `clopperPearsonCi`. pU = 1 -> null upper bound.

## R5 Unpaired difference
- Decision: Newcombe 1998 (Stat Med 17:873-890) method 10: with Wilson limits (l_i, u_i) of p_i = k_i/n_i at z for the
  level, lower = d - sqrt((p1 - l1)^2 + (u2 - p2)^2), upper = d + sqrt((u1 - p1)^2 + (p2 - l2)^2), d = p1 - p2;
  z = Phi^-1(1 - (1 - level)/2) from the oracle's normal quantile (0.95 uses 1.959963984540054 exactly).

## R6 Parity placement
- Decision: new rows ride the existing `studio stats` calls: association entries for the MG-721 reference cases of
  spearman, mann_whitney_auc, cluster_mean_t, cohen_kappa plus synthetic Cliff, constant and empty edges; extra
  `mcnemar_odds_ratio` rows on the paired proportion entries and `newcombe_unpaired_score` rows on the independent ones;
  a new `power` group for design_effect and effective_n (the Python builder `power_expected` exists). One planted value
  in the power group; the association group's existing planted row stays.
- Bootstrap rows (spearman interval) compare the estimate only (research R10).

## R7 Independence reading list
- Read: MG-721 reference case args and values, contracts specs/900, 901, 903, 705 (signatures only), the product's
  result JSON from running `studio stats`, test_stats_parity.py builders (which stats.py function backs each block).
- Not read: stats.py bodies, src/analysis bodies.
