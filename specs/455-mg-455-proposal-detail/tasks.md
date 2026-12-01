# Tasks: MG-455 Proposal detail

**Input**: spec.md, plan.md, data-model.md, contracts/proposal-detail.md, research.md
**Tests**: required (test-first, red-phase log).

## Phase 1: Setup

- [X] T001 Register `core.proposal_detail` in tests/composer_review.cmake
- [X] T002 [P] Register source S813 and write docs/round3/research/mg-455-proposal-detail.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/proposal_detail.h with failing stubs in src/orchestration/proposal_detail.cpp
- [X] T004 Write tests/core_standalone/proposal_detail_check.cpp and tests/gui/test_proposal_detail_panel.cpp; record the red phase in .autonomy/evidence/MG-455/

## Phase 3: User Story 1 - Understand one proposal (P1)

- [X] T005 [US1] Implement proposalDetail: provenance and source label, base/candidate versions, stale, per-note changes with bar and beat, exact changed region, measures (unknown kept), linked audit rows, text

## Phase 4: User Story 2 - Stated summary, honestly labelled (P1)

- [X] T006 [US2] Implement recordCandidateRationale / candidateRationale ("summary <= 2000 bytes", "<= 64 findings", "finding bar >= 1, message 1..500 bytes", idempotent, orch.rationale.exists, read-only refused) and the fixed heading and disclaimer in the text

## Phase 5: User Story 3 - Stale and corrected proposals (P2)

- [X] T007 [US3] Report a stale base (record branch or main head differs from the base token) in detail and text

## Phase 6: Panel and polish

- [X] T008 Implement src/gui/proposal_detail_panel.{h,cpp} (header, rationale, change table, measure table, full text, status)
- [X] T009 [P] Capability map rows (docs/round3/ux/capability-map.md)
- [X] T010 Release build, targeted ctest (candidate store and audit regressions), core-only build/ctest, research and ux checks; logs and README in .autonomy/evidence/MG-455/

## Dependencies

T003 -> T004 -> US1 -> US2 -> US3 -> panel.

## Optional real validation (not automated, not claimed)

Inspect a real Claude or Qwen result's detail once the owner authorizes a real provider run (not done here).
