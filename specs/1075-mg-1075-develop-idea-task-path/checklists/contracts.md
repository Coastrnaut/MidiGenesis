# Contract Requirements Checklist: Develop-idea task path (MG-1075)

**Purpose**: Unit tests for the requirements of import, hook protection, scope display, accept/reject/undo, stale
refusal, offline/no-resend, task log honesty and keyboard reachability
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/develop-idea.md](../contracts/develop-idea.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are import refusals (not MIDI, empty, cancelled at the unsaved-changes question) each specified with their effect on the song? [Completeness, Spec §FR-001, §FR-002, contract]
- [x] CHK002 - Does the spec say what the import status reports, including import warnings from the reader? [Gap, Spec §US1 scenario 1]
- [x] CHK003 - Are the panel's controls listed with names a keyboard and screen-reader user can reach? [Gap, contract]
- [x] CHK004 - Are the task log fields for hook exactness and the stale outcome specified? [Completeness, Spec §FR-009, data-model]

## Requirement Clarity

- [x] CHK005 - Is "the hook's bars" defined so the scope is reproducible? [Clarity, Spec §Clarifications, §FR-004]
- [x] CHK006 - Is the scope display wording specified line by line (changes, protected, not protected, strategies, undo)? [Clarity, Spec §FR-005, research R4]
- [x] CHK007 - Is "hook exact" defined by named note fields and an independent reading? [Clarity, Spec §US1 scenario 3, §SC-001]
- [x] CHK008 - Is the stale message's content (cause, versions, action) specified? [Clarity, Spec §FR-007, research R5]

## Requirement Consistency

- [x] CHK009 - Do the clarification on attached-mode acceptance and the plan's single-writer accept path describe the same path? [Consistency, Spec §Clarifications Q3, §FR-006, research R2]
- [x] CHK010 - Are the proposal states consistent between the spec entity, the data model and the contract (pending, accepted, rejected, out of date)? [Consistency, Spec §Key Entities, data-model]
- [x] CHK011 - Is the edge case "existing bass or drum track" consistent with FR-004 (only missing tracks added and regenerated)? [Consistency, Spec §Edge Cases, §FR-004]

## Scenario Coverage

- [x] CHK012 - Are reject, accept, undo and stale each covered by an acceptance scenario? [Coverage, Spec §US1-US3]
- [x] CHK013 - Is the unlocked-hook case (no protection) covered with a visible warning and a way to lock? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is a second request while a job runs addressed? [Coverage, Spec §Edge Cases]

## Non-Functional

- [x] CHK015 - Are zero outbound connections and no automatic resend/retry/merge stated as requirements? [Non-functional, Spec §FR-007, §FR-008]
- [x] CHK016 - Are human task time and scope clarity required to read "not evaluated" with no simulated participant? [Honesty, Spec §FR-009, §SC-004]
- [x] CHK017 - Is import provenance (imported marking, rights not set automatically) stated? [Provenance, Spec §Assumptions, plan]

## Dependencies & Assumptions

- [x] CHK018 - Are the MG-1060 core functions relied on and the strategy defaults stated as assumptions? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is the hook fixture stated to be synthetic and owned? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-10 (agent evaluation at the lead's request): CHK002 fixed (FR-001 reports import warnings),
  CHK003 fixed (FR-010 keyboard reachability and accessible names), CHK009 fixed (FR-006 names the document as the one
  writer, committing through the workspace compare-and-commit when attached); every other item met. 19/19.

- `/speckit-implement` reads checklist state but does not change markers.
