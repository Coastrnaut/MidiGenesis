# Tasks: Three-way cost attribution and a cost per completed attempt (MG-2520)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cost-attribution.md

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/2520-mg-2520-extends-mg-463-cost-and-token-view-privacy-provider-consent/RESUME.md

## Phase 2: Foundational

- [ ] T002 Add `CostAttribution` and `costAttribution(const CostTokenView&)` in include/midigenesis/workspace/cost_token_view.h and src/workspace/cost_token_view.cpp ("perCompletedMicros: floor((reported + reserved) / completed); absent with 0 completed"; lowerBound = unknownAttempts > 0; line per the contract)

## Phase 3: User Story 1 and 2 (P1)

**Independent test**: backlog.r8_247.ac01 (US1) and backlog.r8_247.ac02 (US2)

- [ ] T003 [US1] Check program tests/core_standalone/mg2520_cost_attribution_check.cpp mode `attribution`: hand-built rows (estimate 0.30, reserved_estimate 0.50, unknown, released none) give the exact buckets; planted two-bucket fold refused
- [ ] T004 [US2] Same program mode `denominator`: 2 completed without unknown (exact figure), with an unknown (lower bound, "at least"), 0 completed ("none (0 completed)"); register both modes in tests/privacy_provider.cmake

## Phase 4: Polish

- [ ] T005 Build, run the quickstart regex plus `^governance\.(interface_index|r6_test_honesty)$`, fill plan Results, delete RESUME.md

## Dependencies

T002 -> T003 -> T004 -> T005.

## Strategy

Both stories share one function; deliver together.
