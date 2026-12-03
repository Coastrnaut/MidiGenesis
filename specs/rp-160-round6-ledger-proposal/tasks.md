# Tasks: RP-160 Round 6 ledger proposal

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md

## Phase 1: Setup

- [ ] T001 Create docs/lab/round6/tools/ and the feature table generator docs/lab/round6/tools/build_proposal.py (Round 5 wrapper keys: format, historical_count, new_count, cumulative_count, plan, owner_plan, warning, features)

## Phase 2: Foundational

- [ ] T002 Write docs/lab/round6/tools/validate_round6.py: pending-record keys equal a Round 5 pending record plus only speckit_prompts, paper_claims, theme, experiments, evidence_expected, files, kind, cost; DAG check with root MG-643; batch disjointness; prompts and experiments cross-links; inventory coverage

## Phase 3: US1 convertible records

- [ ] T003 [US1] Enter every R6 feature (name, phase, predecessors, scope, measurable acceptance naming ctest or evidence, paper_claims, theme, experiments, files, kind, cost, blocker for capped/local-model; experiment features: acceptance = registered analysis ran and result recorded incl. null or contrary, with manifest) in docs/lab/round6/tools/build_proposal.py
- [ ] T004 [US1] Generate docs/lab/round6/ledger-proposal.json and run the validator schema and DAG checks

## Phase 4: US2 batch plan

- [ ] T005 [US2] Compute batches (<= 6 build plus <= 2 research-only, disjoint files, predecessors earlier) into the batches key of docs/lab/round6/ledger-proposal.json

## Phase 5: Polish

- [ ] T006 Run validator, quality-gate scan; update docs/lab/round6/ledger.json RP-160 and specs/rp-160-round6-ledger-proposal/status.md

## Dependencies

Cross-feature order: RP-160 (feature table) -> RP-162 (experiments) -> RP-161 (prompts) -> RP-159 (plan, coverage). Within this feature, phases run in order.

## Implementation strategy

MVP = US1; later stories are passes over the same document.
