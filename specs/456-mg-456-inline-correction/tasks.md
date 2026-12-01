# Tasks: MG-456 Inline correction

**Input**: spec.md, plan.md, data-model.md, contracts/inline-correction.md, research.md
**Tests**: required (test-first, red-phase log).

## Phase 1: Setup

- [X] T001 Register `core.inline_correction` in tests/composer_review.cmake
- [X] T002 [P] Register source S814 and write docs/round3/research/mg-456-inline-correction.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/inline_correction.h with failing stubs in src/orchestration/inline_correction.cpp
- [X] T004 Write tests/core_standalone/inline_correction_check.cpp (mode fixture with a locked bar-1 root) and tests/gui/test_inline_correction_panel.cpp; record the red phase in .autonomy/evidence/MG-456/

## Phase 3: User Story 1 - Correct without losing the original (P1)

- [X] T005 [US1] Implement requestCorrection / correctionRequests (person only; instruction valid on the parent's music; instruction blob + candidate.correction event)
- [X] T006 [US1] Implement storeCorrectionCandidate: instruction check on the parent's music, combined change vs base under the task scope, child via storeIngestedCandidate (same task and base), candidate.lineage event; parent untouched

## Phase 4: User Story 2 - Locks and scope (P1)

- [X] T007 [US2] Implement refusals (orch.correction.scope / locked / task_scope / noop / unknown_request, wrong role) storing nothing, and nativeCorrectionPatch ("transpose -24..24", "velocity -126..126", "remove", "lengthen -90..300 percent capped at the instruction's end"; locked notes skipped)

## Phase 5: User Story 3 - Durable history (P2)

- [X] T008 [US3] Implement candidateLineage / lineageChain (cycle refusal) and idempotent repeats

## Phase 6: Panel and polish

- [X] T009 Implement src/gui/inline_correction_panel.{h,cpp}
- [X] T010 [P] Capability map rows (docs/round3/ux/capability-map.md)
- [X] T011 Release build, targeted ctest (candidate store, region instructions, guided regressions), core-only build/ctest, research and ux checks, governance/docs subset; logs and README in .autonomy/evidence/MG-456/

## Dependencies

T003 -> T004 -> US1 -> US2 -> US3 -> panel.

## Optional real validation (not automated, not claimed)

A provider-produced correction (Claude or Qwen) once the owner authorizes a real run; not done here.

## Phase 7: Convergence

- [X] T012 Assert the remove and lengthen native corrections (length capped at the end of the instruction's bars, locked notes skipped) in tests/core_standalone/inline_correction_check.cpp per FR-008 (partial)
