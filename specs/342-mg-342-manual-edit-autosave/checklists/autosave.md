# Autosave Requirements Quality Checklist: MG-342 Manual edit autosave

**Purpose**: Reviewer-owned "unit tests for the requirements" of manual edit autosave (debounce, transient previews,
truthful save badge, failure handling, regressions, invariants)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated unchecked; the lead reviews.

## Requirement Completeness

- [x] CHK001 - Are the debounce default and its allowed range both stated, including the meaning of zero? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 - Is the maximum delay for continuous editing specified with default and bounds relative to the debounce? [Completeness, Spec §FR-001]
- [x] CHK003 - Are all actions that must store pending edits first enumerated (undo, redo, approval, compile, export, close)? [Completeness, Spec §FR-007]
- [x] CHK004 - Are the badge states and the information each shows (version, reason, retry) fully listed? [Completeness, Spec §FR-004, §FR-008]
- [x] CHK005 - Is the content and length bound of the combined label of a coalesced version defined? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK006 - Is "completed edit" defined precisely enough to tell it apart from a preview update? [Clarity, Spec §Assumptions]
- [x] CHK007 - Is "saved names the stored version" defined as equality with the stored head rather than the last attempted version? [Clarity, Spec §FR-004]
- [x] CHK008 - Is the distinction between a workspace refusal and a storage failure defined by observable criteria? [Clarity, Spec §FR-005, §FR-006]

## Requirement Consistency

- [x] CHK009 - Is the retry policy consistent between FR-005 (no automatic loop) and the clarification about what triggers a retry? [Consistency, Spec §Clarifications]
- [x] CHK010 - Is the reported revision token while edits are pending consistent with the stale-refusal rules of MG-327? [Consistency, Spec §Clarifications]
- [x] CHK011 - Do the legacy-mode badge rules avoid naming a stored version, consistent with FR-004? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 measurable with simulated time and counts of stored versions? [Measurability, Spec §SC-001..004]
- [x] CHK013 - Is "zero writes during any preview" stated as a countable criterion? [Measurability, Spec §NFR-001, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are requirements defined for an edit refused because it touches locked material? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Are requirements defined for an edit that results in no change? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Are requirements defined for a preview started while an edit is pending, and for a second preview? [Coverage, Spec §Edge Cases]
- [x] CHK017 - Is the close-with-failed-store scenario specified without claiming the song was saved? [Coverage, Spec §US4]
- [x] CHK018 - Is the read-only (second instance) case covered? [Coverage, Spec §FR-006]

## Non-Functional, Invariants and Human Control

- [x] CHK019 - Is the requirement that all stored edits use the single compare-and-commit path (lock and stale checks) explicit? [Invariant, Spec §FR-001]
- [x] CHK020 - Is the pause of paid requests while persistence fails traced to the MG-337 critical-persistence rule? [Durability, Spec §FR-005]
- [x] CHK021 - Is "no network access" stated for this feature? [Network, Spec §NFR-003]
- [x] CHK022 - Are keyboard access and an accessible name required for the badge and its Retry action? [Accessibility, Spec §FR-008]
- [x] CHK023 - Does the spec avoid any hardware or power-cut durability claim? [Honesty, Spec §Non-goals]
- [x] CHK024 - Is it stated that badge and labels carry no paths or credentials? [Privacy, Spec §NFR-004]

## Regression and Evidence

- [x] CHK025 - Is preservation of existing behaviour (legacy mode, debounce 0 = per-gesture versions) a requirement with a test? [Regression, Spec §FR-010]
- [x] CHK026 - Is the evidence expected (red phase, Release and Qt-free core runs, logs) identified? [Evidence, Plan §Testing]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items are for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; saved-only-after-commit autosave, AI-key-refusing checkpoints, non-deleting journal maintenance, ordered shutdown and provider-free recovery cross-checked against tests.
