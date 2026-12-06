# Planted experiment registry (MG-666 runner tests)

Synthetic entries only; tests/r6/runner/plant.py fills the Index hashes when it builds a planted root.

## Index

| Entry | Title | Weight | Family | Moves | Features | Cost | Entry sha256 |
|---|---|---|---|---|---|---|---|
| [E90](#e90) | Planted no-effect contrast | contrast | - | - | R6-002 | offline | `{E90}` |
| [E91](#e91) | Planted contrast without data for one arm | contrast | - | - | R6-002 | offline | `{E91}` |
| [E92](#e92) | Planted contrast naming an unvalidated method | contrast | - | - | R6-002 | offline | `{E92}` |
| [E93](#e93) | Planted census through the studio CLI | census | - | - | R6-002 | offline | `{E93}` |
| [E94](#e94) | Planted supporting contrast | contrast | - | - | R6-002 | offline | `{E94}` |
| [E95](#e95) | Planted contrast whose analysis returns a Holm-adjusted p | contrast | - | - | R6-002 | offline | `{E95}` |
| [E96](#e96) | Planted entry without its analysis | check | - | - | R6-002 | offline | `{E96}` |
| [E97](#e97) | Planted contrast whose analysis omits the MDE | contrast | - | - | R6-002 | offline | `{E97}` |

## E90

<a id="e90"></a>

- **Title**: Planted no-effect contrast
- **Evidence weight**: contrast
- **Claim family (Holm)**: C90-R1
- **Claim reasons it may move**: C90-R1
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E90 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-666 runner tests.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, percentile_bootstrap_ci
- **Fallback method**: sign_test
- **Support predicate**: p_raw < 0.05 and shift > 0
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E90 if supported.
- **Back to the paper if null**: Planted consequence of E90 if no effect at the stated MDE (equivalence margin 0.2).
- **Back to the paper if contrary**: Planted consequence of E90 if contrary.

## E91

<a id="e91"></a>

- **Title**: Planted contrast without data for one arm
- **Evidence weight**: contrast
- **Claim family (Holm)**: C91-R1
- **Claim reasons it may move**: C91-R1
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E91 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-666 runner tests.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, percentile_bootstrap_ci
- **Fallback method**: sign_test
- **Support predicate**: p_raw < 0.05 and shift > 0
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E91 if supported.
- **Back to the paper if null**: Planted consequence of E91 if no effect at the stated MDE (equivalence margin 0.2).
- **Back to the paper if contrary**: Planted consequence of E91 if contrary.

## E92

<a id="e92"></a>

- **Title**: Planted contrast naming an unvalidated method
- **Evidence weight**: contrast
- **Claim family (Holm)**: C92-R1
- **Claim reasons it may move**: C92-R1
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E92 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-666 runner tests.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, unvalidated_test
- **Fallback method**: sign_test
- **Support predicate**: p_raw < 0.05 and shift > 0
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E92 if supported.
- **Back to the paper if null**: Planted consequence of E92 if no effect at the stated MDE (equivalence margin 0.2).
- **Back to the paper if contrary**: Planted consequence of E92 if contrary.

## E93

<a id="e93"></a>

- **Title**: Planted census through the studio CLI
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E93 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-666 runner tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: every studio call exits 0 with ok true
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E93 if supported.
- **Back to the paper if null**: Planted consequence of E93 if no effect at the stated MDE (equivalence margin 0.2).
- **Back to the paper if contrary**: Planted consequence of E93 if contrary.

## E94

<a id="e94"></a>

- **Title**: Planted supporting contrast
- **Evidence weight**: contrast
- **Claim family (Holm)**: C94-R1
- **Claim reasons it may move**: C94-R1
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E94 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-666 runner tests.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, percentile_bootstrap_ci
- **Fallback method**: sign_test
- **Support predicate**: p_raw < 0.05 and shift > 0
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E94 if supported.
- **Back to the paper if null**: Planted consequence of E94 if no effect at the stated MDE (equivalence margin 0.2).
- **Back to the paper if contrary**: Planted consequence of E94 if contrary.

## E95

<a id="e95"></a>

- **Title**: Planted contrast whose analysis returns a Holm-adjusted p
- **Evidence weight**: contrast
- **Claim family (Holm)**: C95-R1
- **Claim reasons it may move**: C95-R1
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E95 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-666 runner tests.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, percentile_bootstrap_ci
- **Fallback method**: sign_test
- **Support predicate**: p_raw < 0.05 and shift > 0
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E95 if supported.
- **Back to the paper if null**: Planted consequence of E95 if no effect at the stated MDE (equivalence margin 0.2).
- **Back to the paper if contrary**: Planted consequence of E95 if contrary.

## E96

<a id="e96"></a>

- **Title**: Planted entry without its analysis
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E96 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-666 runner tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: invariant holds
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E96 if supported.
- **Back to the paper if null**: Planted consequence of E96 if no effect at the stated MDE (equivalence margin 0.2).
- **Back to the paper if contrary**: Planted consequence of E96 if contrary.

## E97

<a id="e97"></a>

- **Title**: Planted contrast whose analysis omits the MDE
- **Evidence weight**: contrast
- **Claim family (Holm)**: C97-R1
- **Claim reasons it may move**: C97-R1
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E97 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-666 runner tests.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, percentile_bootstrap_ci
- **Fallback method**: sign_test
- **Support predicate**: p_raw < 0.05 and shift > 0
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E97 if supported.
- **Back to the paper if null**: Planted consequence of E97 if no effect at the stated MDE (equivalence margin 0.2).
- **Back to the paper if contrary**: Planted consequence of E97 if contrary.
