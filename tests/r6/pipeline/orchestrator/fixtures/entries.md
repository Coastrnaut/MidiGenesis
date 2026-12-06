# Planted experiment registry (MG-786 pipeline tests)

Synthetic entries only; tests/r6/pipeline/orchestrator/pipeline_plant.py keeps the selected entries and fills the Index hashes.

## Index

| Entry | Title | Weight | Family | Moves | Features | Cost | Entry sha256 |
|---|---|---|---|---|---|---|---|
| [E81](#e81) | Planted census A | census | - | - | R6-076 | offline | `{E81}` |
| [E82](#e82) | Planted census B | census | - | - | R6-076 | offline | `{E82}` |
| [E83](#e83) | Planted census after A and B | census | - | - | R6-076 | offline | `{E83}` |
| [E84](#e84) | Planted entry whose analysis fails | census | - | - | R6-076 | offline | `{E84}` |
| [E85](#e85) | Planted entry after the failing one | census | - | - | R6-076 | offline | `{E85}` |
| [E86](#e86) | Planted entry needing a paid arm | census | - | - | R6-076 | paid | `{E86}` |
| [E87](#e87) | Planted entry needing a live local model | census | - | - | R6-076 | live-local | `{E87}` |

## E81

<a id="e81"></a>

- **Title**: Planted census A
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E81 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-786 pipeline tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: every studio call exits 0 with ok true
- **Cost class**: offline
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E81 if supported.
- **Back to the paper if null**: Planted consequence of E81 if null.
- **Back to the paper if contrary**: Planted consequence of E81 if contrary.

## E82

<a id="e82"></a>

- **Title**: Planted census B
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E82 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-786 pipeline tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: every studio call exits 0 with ok true
- **Cost class**: offline
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E82 if supported.
- **Back to the paper if null**: Planted consequence of E82 if null.
- **Back to the paper if contrary**: Planted consequence of E82 if contrary.

## E83

<a id="e83"></a>

- **Title**: Planted census after A and B
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E83 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-786 pipeline tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: every studio call exits 0 with ok true
- **Cost class**: offline
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E83 if supported.
- **Back to the paper if null**: Planted consequence of E83 if null.
- **Back to the paper if contrary**: Planted consequence of E83 if contrary.

## E84

<a id="e84"></a>

- **Title**: Planted entry whose analysis fails
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E84 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-786 pipeline tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: every studio call exits 0 with ok true
- **Cost class**: offline
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E84 if supported.
- **Back to the paper if null**: Planted consequence of E84 if null.
- **Back to the paper if contrary**: Planted consequence of E84 if contrary.

## E85

<a id="e85"></a>

- **Title**: Planted entry after the failing one
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E85 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-786 pipeline tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: every studio call exits 0 with ok true
- **Cost class**: offline
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E85 if supported.
- **Back to the paper if null**: Planted consequence of E85 if null.
- **Back to the paper if contrary**: Planted consequence of E85 if contrary.

## E86

<a id="e86"></a>

- **Title**: Planted entry needing a paid arm
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E86 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-786 pipeline tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: every studio call exits 0 with ok true
- **Cost class**: paid
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E86 if supported.
- **Back to the paper if null**: Planted consequence of E86 if null.
- **Back to the paper if contrary**: Planted consequence of E86 if contrary.

## E87

<a id="e87"></a>

- **Title**: Planted entry needing a live local model
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Build configuration per arm**: every arm: release
- **Primary metric**: planted primary of E87 (synthetic, no music).
- **Analysis plan**: planted fixture entry for the MG-786 pipeline tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: every studio call exits 0 with ok true
- **Cost class**: live-local
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures are excluded.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest.
- **Back to the paper if supported**: Planted consequence of E87 if supported.
- **Back to the paper if null**: Planted consequence of E87 if null.
- **Back to the paper if contrary**: Planted consequence of E87 if contrary.
