## E03

**Synthetic new entry (precision)**

- **Evidence weight**: contrast
- **Claim family (Holm)**: C04-R1
- **Claim reasons it may move**: C04-R1
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 briefs x 10 paraphrases = 240 pairs; unit = brief. Brief-cluster bootstrap for the primary; precision-only (half-width about 0.03 at agreement 0.95).
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, holm
- **Fallback method**: sign_test
- **Support predicate**: p_raw < 0.05 and hl_shift > 0
- **Back to the paper if supported**: The claim reason holds.
- **Back to the paper if null**: Equivalent within margin 0.5 points.
- **Back to the paper if contrary**: The claim reason narrows.
