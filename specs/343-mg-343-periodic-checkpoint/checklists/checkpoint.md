# Checkpoint Requirements Quality Checklist: MG-343 Periodic checkpoint

**Purpose**: Reviewer-owned "unit tests for the requirements" of periodic checkpoints (interval, dirty/error state,
stage and close, event-driven edits, AI outcomes, invariants, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked; the lead reviews.

## Requirement Completeness

- [x] CHK001 - Are the interval default, bounds and the reference point of the interval all stated? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK002 - Are all events that write a checkpoint at once (stage, close, session start, manual) enumerated? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the draft keys that make up session metadata named? [Completeness, Spec §Clarifications]
- [x] CHK004 - Are the reserved AI-outcome keys listed explicitly? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "dirty" defined so that setting identical text is not a change while removing a draft is? [Clarity, Spec §Edge Cases]
- [x] CHK006 - Is it clear that checkpoint success must not mark manual edits saved? [Clarity, Spec §FR-009]
- [x] CHK007 - Is the retry timing after a failed checkpoint specified (no tight loop)? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 - Is the failure model consistent with MG-337 (sticky, paid work pauses) and with the read-only exception? [Consistency, Spec §FR-004]
- [x] CHK009 - Is the "no versions from checkpoints" rule consistent with the MG-342 event-driven autosave? [Consistency, Spec §FR-005, US4]
- [x] CHK010 - Is the clarification on shared save status vs scheduler error consistent with FR-004? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-004 countable with a simulated clock (0 writes when clean, 6 per minute of typing)? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are failure and recovery-from-failure scenarios both specified? [Coverage, Spec §US3]
- [x] CHK013 - Is legacy (non-workspace) behaviour stated as unchanged? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is the read-only second-instance case covered? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Is restoring the stored drafts on reopen required to remain unchanged? [Regression, Spec §FR-008]

## Non-Functional, Invariants and Human Control

- [x] CHK016 - Is "no network" and "Qt-free core" stated? [Network, Spec §NFR-002]
- [x] CHK017 - Is it stated that checkpoints carry no credentials or paths? [Privacy, Spec §NFR-002]
- [x] CHK018 - Is it stated that drafts are never the accepted plan (MG-328) and checkpoints never change locks or versions? [Invariant, Spec §FR-005, Design basis]
- [x] CHK019 - Is the visibility of a checkpoint failure to the person (badge/status) required? [Human control, Spec §US3]
- [x] CHK020 - Are keyboard/accessibility requirements needed for any new control, or is it explicitly none? [Accessibility, Spec §NFR-003]

## Evidence

- [x] CHK021 - Is the expected evidence (red phase, Release and core runs, real-workspace studio test) identified? [Evidence, Plan §Testing]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items are for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; saved-only-after-commit autosave, AI-key-refusing checkpoints, non-deleting journal maintenance, ordered shutdown and provider-free recovery cross-checked against tests.
