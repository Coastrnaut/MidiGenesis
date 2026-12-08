## E03

**Synthetic new entry (two_p)**

- **Evidence weight**: contrast
- **Claim family (Holm)**: C04-R1
- **Claim reasons it may move**: C04-R1
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Unit = brief, n = 24 paired. Power: exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at a standardised paired effect d 0.55 power 0.81.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and p_value < 0.01
- **Back to the paper if supported**: The claim reason holds.
- **Back to the paper if null**: Equivalent within margin 0.5 points.
- **Back to the paper if contrary**: The claim reason narrows.
