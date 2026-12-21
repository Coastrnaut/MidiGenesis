# Requirements Quality Checklist: section contrast parts (MG-3040)

**Purpose**: Validate that the report requirements are complete, clear and testable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Is each of the five contributions required as its own field? [Completeness, Spec §FR-002, FR-003]
- [ ] CHK002 - Is the skipped-segment flag with its reason required? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK003 - Is each contribution defined with a formula and range? [Clarity, Clarifications]
- [ ] CHK004 - Are "voicing" and "material" defined in plain words? [Clarity, Assumptions]
- [ ] CHK005 - Is the bar grid for onset positions stated? [Clarity, research.md]

## Requirement Consistency

- [ ] CHK006 - Is the "no metric change" rule consistent across clarifications, FR-006 and SC-003? [Consistency]
- [ ] CHK007 - Does the segmentation agree with song.section_contrast's (FR-001)? [Consistency]

## Scenario and Edge Case Coverage

- [ ] CHK008 - Are fewer-than-two segments, drum-only sides and fallback segmentation covered? [Edge Case]
- [ ] CHK009 - Is an unmeasurable contribution null with a reason rather than 0? [Exception Flow, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK010 - Does each AC have a planted run the test must reject? [Measurability, Spec §SC-002]
- [ ] CHK011 - Can "moves alone" be measured exactly (others equal 0)? [Measurability, Spec §SC-001]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
