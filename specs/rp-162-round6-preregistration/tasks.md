# Tasks: RP-162 Round 6 experiment preregistration

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md

## Phase 1: Setup

- [x] T001 Create docs/lab/round6/experiments-r6.md with the shared conventions section (alpha 0.05 two-sided, Holm, Wilson 95%, bootstrap 10,000 seed 20261203, freeze rule, exclusions, cost classes, provider rules)

## Phase 2: US1 runnable entries

- [x] T002 [US1] Write one entry E-NN per experiment in docs/lab/round6/experiments-r6.md with every FR-001 field and FR-006 provider rules where relevant

## Phase 3: US2 results back to paper

- [x] T003 [US2] Add the results-back-to-paper table (support / null / contrary wording per claim) in docs/lab/round6/experiments-r6.md

## Phase 4: Polish

- [x] T004 Run docs/lab/round6/tools/validate_round6.py (fields, 1:1 with ledger-proposal experiments) and the quality-gate scan; update docs/lab/round6/ledger.json RP-162 and specs/rp-162-round6-preregistration/status.md

## Dependencies

Cross-feature order: RP-160 (feature table) -> RP-162 (experiments) -> RP-161 (prompts) -> RP-159 (plan, coverage). Within this feature, phases run in order.

## Implementation strategy

MVP = US1; later stories are passes over the same document.
