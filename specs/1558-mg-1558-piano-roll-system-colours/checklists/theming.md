# Theming and Accessibility Requirements Checklist: Piano roll in the system high-contrast colours

**Purpose**: Unit tests for the requirements of MG-1558 (theming and accessibility)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all roll surfaces that take a system colour named (background, row shade, text, bar and beat lines, selection, cursor)? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 - Is it stated which roll colours do NOT change (track colours, patterns, outlines, labels)? [Completeness, Spec §FR-007]
- [x] CHK003 - Is the source of each system colour (which of the four pairs) stated per roll surface? [Completeness, Data model]

## Requirement Clarity

- [x] CHK004 - Is "the cursor" defined so that a tester knows which drawn element it is? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "the system high-contrast theme is on" defined by an observable system setting rather than by appearance? [Clarity, Assumptions]
- [x] CHK006 - Is it specified which studio theme choices take the system pairs? [Clarity, Spec §FR-001, Clarifications]

## Requirement Consistency

- [x] CHK007 - Are the edge cases (explicit Light/Dark wins) consistent with FR-001's condition? [Consistency]
- [x] CHK008 - Is the beat-line rule consistent between FR-002 and the clarification (dashed, window text)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 - Can SC-001 be measured by comparing exact colour values? [Measurability, Spec §SC-001]
- [x] CHK010 - Does SC-002 define the reference ("before this feature") precisely enough to check identity? [Measurability, Spec §SC-002]
- [x] CHK011 - Does every acceptance scenario of User Story 1 have Given/When/Then? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is a live switch of the system theme (on to off and back) covered? [Coverage, Spec §FR-006]
- [x] CHK013 - Is the behaviour on platforms without a system high-contrast flag stated? [Edge Case]
- [x] CHK014 - Is the case of a non-opaque system colour addressed? [Edge Case]

## Non-Functional, Dependencies and Assumptions

- [x] CHK015 - Is it stated that nothing is stored or sent (display only)? [Privacy, Data model]
- [x] CHK016 - Is the assumption that tests simulate the system theme (no real setting changed) documented? [Assumption]
- [x] CHK017 - Is the Qt-free core constraint for the colour mapping stated? [Constraint, Plan]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
