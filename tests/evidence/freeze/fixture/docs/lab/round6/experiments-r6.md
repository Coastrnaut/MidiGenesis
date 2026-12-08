# Synthetic experiments file (MG-914 evidence.r7_freeze fixture; not a registered entry list)

## Index

| Entry | Title | Weight | Family | Moves | Features | Cost | Entry sha256 |
|---|---|---|---|---|---|---|---|
| [E01](#e01) | Synthetic census | check | - | - | R6-000 | offline | `5ea424c42cc607f5c31e01a5f1ca6695b93083e23fa94a58744ef4a523c7bb36` |
| [E02](#e02) | Synthetic contrast | contrast | C02-R1 | C02-R1 | R6-000 | offline | `dcbca7aebe793fc1925cd14ea1da9a79bf064c32b8a06bb9a68b7d927ac74964` |

## E01

**Synthetic census**

- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: arm 1: release; arm 2: core-release; arm 3: fp-fast-probe
- **Units, sample size and power or precision**: Descriptive census of a frozen set; no inferential test and no interval.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: identity_rate(arm1, arm2) == 1.0
- **Back to the paper if supported**: The census holds.
- **Back to the paper if null**: Not applicable for a census.
- **Back to the paper if contrary**: The census fails.

## E02

**Synthetic contrast**

- **Evidence weight**: contrast
- **Claim family (Holm)**: C02-R1
- **Claim reasons it may move**: C02-R1, C03-R2
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: S3: unit = brief (mean over 5 seeds), n = 24 paired full vs flat. Power: exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at a standardised paired effect d 0.55 power 0.81 at the family level.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, hodges_lehmann, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and hl_shift(full - flat) > 0 (synthetic ≥ text)
- **Back to the paper if supported**: The claim reason holds.
- **Back to the paper if null**: Equivalent within margin — 0.4 points (unit of the primary estimate).
- **Back to the paper if contrary**: The claim reason narrows.
