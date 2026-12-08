# Planted experiments file (MG-915 runner tests; synthetic)

## Index

| Entry | Title | Weight | Family | Moves | Features | Cost | Entry sha256 |
|---|---|---|---|---|---|---|---|
| [E01](#e01) | t | w | f | m | R6-000 | offline | `b5abc0eaad6aa76d56ccc60cd7eabdc87b773ea6d8692c076ae48c2508e86a1d` |
| [E02](#e02) | t | w | f | m | R6-000 | offline | `b82ef8dcfc9f641d2b52a17a73d1f641e7d8e3bf621448b8f0571a508ba3aec9` |
| [E03](#e03) | t | w | f | m | R6-000 | offline | `dc02ac22392ae5391bd204e038ba6e4e2962aa68c1a6445046444df09696b415` |

## E01

**Planted census**

- **Evidence weight**: check
- **Claim family (Holm)**: none
- **Claim reasons it may move**: none
- **Build configuration per arm**: arm 1: release; arm 2: core-release
- **Units, sample size and power or precision**: Unit = brief, n = 24 paired. Power: exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at a standardised paired effect d 0.55 power 0.81.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: rate == 1.0
- **Back to the paper if supported**: The claim reason holds.
- **Back to the paper if null**: Not applicable for a census.
- **Back to the paper if contrary**: The claim reason narrows.

## E02

**Planted contrast with an unvalidated method**

- **Evidence weight**: contrast
- **Claim family (Holm)**: C02-R1
- **Claim reasons it may move**: C02-R1
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Unit = brief, n = 24 paired. Power: exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at a standardised paired effect d 0.55 power 0.81.
- **Methods (R6-127 ids)**: m_ok, m_bad
- **Fallback method**: descriptive
- **Support predicate**: p_raw < 0.05
- **Back to the paper if supported**: The claim reason holds.
- **Back to the paper if null**: Equivalent within margin 0.5 points.
- **Back to the paper if contrary**: The claim reason narrows.

## E03

**Planted contrast, validated methods**

- **Evidence weight**: contrast
- **Claim family (Holm)**: C03-R1
- **Claim reasons it may move**: C03-R1
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Unit = brief, n = 24 paired. Power: exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at a standardised paired effect d 0.55 power 0.81.
- **Methods (R6-127 ids)**: m_ok
- **Fallback method**: sign_test
- **Support predicate**: p_raw < 0.05
- **Back to the paper if supported**: The claim reason holds.
- **Back to the paper if null**: Equivalent within margin 0.5 points.
- **Back to the paper if contrary**: The claim reason narrows.
