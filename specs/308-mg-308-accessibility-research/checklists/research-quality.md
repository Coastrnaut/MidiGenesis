# Research Quality Checklist: MG-308 Accessibility research

**Purpose**: Unit tests for the MG-308 requirements (criterion coverage, measurability, Qt mapping, evidence labelling)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` = reviewer judged the requirement-quality criterion satisfied. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Is the minimum set of WCAG 2.2 criteria enumerated? [Completeness, Spec §FR-001]
- [x] CHK002 - Are platform items (high contrast, reduced motion, screen-reader smoke) required? [Completeness, Spec §FR-001]
- [x] CHK003 - Is a computed contrast table with code-cited colours required? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the formula, thresholds and desktop pixel mapping required to be stated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "measurable criterion" defined (number, key or named property)? [Clarity, Spec §FR-002]
- [x] CHK006 - Is the blending assumption for semi-transparent colours specified? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the conformance level (AA targets, no claim) unambiguous? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Are noncolour-cue requirements consistent with MG-305 F14 and MG-306 ghost/lock decisions? [Consistency, Gap]
- [x] CHK009 - Are keyboard requirements consistent with the AutoCreator accessible keyboard equivalent for the piano roll? [Consistency, Gap]

## Acceptance Criteria Quality

- [x] CHK010 - Is the ratio tolerance (0.01) and result rule specified? [Measurability, Spec §SC-002]
- [x] CHK011 - Is a minimum checklist size stated? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is the case of a theme palette from the platform style (not code constants) handled? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the fallback for Qt versions without contrast/motion hints specified? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are status messages and errors for custom canvases covered for screen readers? [Coverage, Spec §FR-001]
- [x] CHK015 - Are dragging alternatives for note move/resize covered? [Coverage, Spec §FR-001]

## Evidence honesty

- [x] CHK016 - Are manual checks required to be labelled manual and excluded from automated pass counts? [Clarity, Spec §US3]
- [x] CHK017 - Is it stated that manual reviews are not performed in this feature? [Assumption, Spec §Assumptions]
- [x] CHK018 - Are computed ratios distinguished from on-screen measurements? [Clarity, Gap]

## Notes

- Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spec cross-checked against the feature's checker or native tests and its research note.
