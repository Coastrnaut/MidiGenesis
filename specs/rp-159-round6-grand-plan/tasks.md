# Tasks: RP-159 Round 6 grand plan

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md

## Phase 1: Setup

- [ ] T001 Create docs/lab/round6/round6-plan.md skeleton (owner decision summary, golden principles, themes, phases, owner-gated items, limits, coverage)

## Phase 2: US1 owner decision

- [ ] T002 [US1] Write themes T0..T14 with claims/reasons, hypothesis, falsifier, baselines/ablations, cost class, why worth building, features and experiments in docs/lab/round6/round6-plan.md
- [ ] T003 [US1] Generate the 79-reason coverage table (theme or exclusion) from ledger-proposal paper_claims into docs/lab/round6/round6-plan.md

## Phase 3: US2 order and parallelism

- [ ] T004 [US2] Write phases, critical path, batch summary and owner-gated items in docs/lab/round6/round6-plan.md

## Phase 4: US3 results to paper

- [ ] T005 [US3] Write results-back-to-paper lines per theme (support / null / contrary) in docs/lab/round6/round6-plan.md

## Phase 5: Polish

- [ ] T006 Run validator coverage check (79 reasons mapped; each feature in exactly one theme) and quality-gate scan; update docs/lab/round6/ledger.json RP-159 and specs/rp-159-round6-grand-plan/status.md

## Dependencies

Cross-feature order: RP-160 (feature table) -> RP-162 (experiments) -> RP-161 (prompts) -> RP-159 (plan, coverage). Within this feature, phases run in order.

## Implementation strategy

MVP = US1; later stories are passes over the same document.
