# Contract Requirements Checklist: Keyboard journeys, focus, small window and large font (MG-1076)

**Purpose**: Unit tests for the requirements of keyboard journeys, accessible names, focus recovery, layout cells,
report honesty and non-regression
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/](../contracts/)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the keys allowed in the keyboard journeys listed? [Completeness, Spec §US1]
- [x] CHK002 - Are all five focus-loss cases named with their expected target? [Completeness, Spec §US2, §FR-003, §FR-004]
- [x] CHK003 - Is the set of critical controls for the new paths specified, including when each must exist? [Completeness, Spec §FR-005, research R1]
- [x] CHK004 - Are the report's fields named, including the font family and size per text size? [Completeness, Spec §FR-007, contracts/access-report.md]

## Requirement Clarity

- [x] CHK005 - Is "primary next control" defined unambiguously? [Clarity, Spec §Clarifications, §FR-003]
- [x] CHK006 - Is the accessible-name rule (equal to visible text without the access key; documented names for lists) precise? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the scroll-area rule for "reachable" stated measurably (fully inside the viewport after focus)? [Clarity, Spec §FR-005, §Edge Cases]
- [x] CHK008 - Are "visible", "inside the window" and "unclipped" tied to the existing MG-402/MG-534 definitions? [Clarity, research R4]

## Requirement Consistency

- [x] CHK009 - Is FR-005's critical list consistent with controls that are hidden until a state is reached (Export MIDI, Accept)? [Conflict, Spec §FR-005, research R1]
- [x] CHK010 - Is the recovery rule consistent with an open modal dialog keeping focus? [Consistency, Spec §Edge Cases, contracts/focus-recovery.md]
- [x] CHK011 - Are the layout dimensions (3 text sizes x 5 workspaces x 2 levels at 1280 x 720) the same in SC-003, FR-005 and the plan? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Are pointer events, focus outcomes and layout outcomes stated as counts or percentages? [Measurability, Spec §SC-001..003]

## Non-Functional and Non-Regression

- [x] CHK013 - Are assistive technology and manual review required to read "not evaluated"? [Honesty, Spec §FR-007, §SC-004]
- [x] CHK014 - Is non-regression of the MG-568, MG-402 and MG-535 suites a stated requirement? [Non-regression, Spec §FR-008]
- [x] CHK015 - Is the classic shell stated as out of scope (unchanged)? [Scope, Spec §Clarifications]
- [x] CHK016 - Are platform font differences on dev platforms addressed? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK017 - Are the MG-1074/MG-1075 controls this feature depends on named? [Dependency, Spec §FR-005, §FR-006]
- [x] CHK018 - Is the text-size mechanism (MG-535 preference) and the DPI split with MG-402 stated? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-10 (agent evaluation at the lead's request): CHK009 fixed (FR-005 splits always-present and
  state-dependent critical controls, matching research R1), CHK001 fixed (US1 lists the allowed keys); every other item
  met as written. 18/18.

- `/speckit-implement` reads checklist state but does not change markers.
