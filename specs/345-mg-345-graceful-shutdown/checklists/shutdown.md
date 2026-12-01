# Shutdown Requirements Quality Checklist: MG-345 Graceful shutdown

**Purpose**: Reviewer-owned "unit tests for the requirements" of the close sequence (order, generation in progress,
failures and cancel, unrelated closes, invariants, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked; the lead reviews.

## Requirement Completeness

- [x] CHK001 - Is the order of shutdown steps fully specified, including what happens after a failed step? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Are the task states before and after closing specified for queued, running, running-with-sent-request and finished tasks? [Completeness, Spec §US2, §FR-007]
- [x] CHK003 - Are all records that must survive a failed close enumerated? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the person's choices after a failed close (retry, cancel, close anyway) and their effects defined? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "clean close" defined by an observable record (close checkpoint at the stored head)? [Clarity, Spec §FR-002]
- [x] CHK006 - Is "unrelated close" defined precisely (read-only second window, never-writing legacy window, other song)? [Clarity, Spec §US4, Clarifications]
- [x] CHK007 - Is it clear that closing does not wait for an in-flight provider response? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the task-marking rule consistent with the MG-357 restart rule and MG-341 uncertain handling? [Consistency, Spec §Clarifications, §US2]
- [x] CHK009 - Is the treatment of a refused pending edit consistent with MG-342 (discard, report, not a storage failure)? [Consistency, Spec §Clarifications]
- [x] CHK010 - Does the read-only rule (FR-005) agree with MG-343/MG-344 (read-only writes nothing)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-004 objectively countable (versions, drafts, moved tasks, requests sent, records deleted, bytes unchanged)? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is closing twice covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are paused and completed sessions covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the Windows logoff / session-end path covered without user prompts? [Coverage, Spec §FR-009]
- [x] CHK015 - Is legacy-mode behaviour (save/discard/cancel prompt) preserved? [Regression, Spec §Edge Cases]

## Non-Functional, Invariants and Human Control

- [x] CHK016 - Is "never sends or resends" stated? [Network, Spec §FR-003, §NFR-001]
- [x] CHK017 - Is it stated that shutdown never changes locks, accepted versions other than storing the pending edit, or decisions? [Invariant, Spec §FR-003, §FR-007]
- [x] CHK018 - Is any new dialog required to be keyboard accessible (the existing close decider)? [Accessibility, Spec §NFR-004]
- [x] CHK019 - Are messages limited to reasons and counts? [Privacy, Spec §NFR-003]
- [x] CHK020 - Is the no-power-cut-claim limit stated? [Honesty, Spec §NFR-002]

## Evidence

- [x] CHK021 - Is the evidence (core order/state tests, real-file studio tests, unrelated-close byte comparison) identified? [Evidence, Plan §Testing]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items are for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; saved-only-after-commit autosave, AI-key-refusing checkpoints, non-deleting journal maintenance, ordered shutdown and provider-free recovery cross-checked against tests.
