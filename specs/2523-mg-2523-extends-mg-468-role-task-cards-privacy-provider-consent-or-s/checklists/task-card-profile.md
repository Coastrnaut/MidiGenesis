# Task Card Profile Name Requirements Quality Checklist: MG-2523

**Purpose**: Unit tests for the requirements of the profile name on task cards
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness and Clarity

- [ ] CHK001 - Is the exact provider-line text defined for labelled, unlabelled, unknown and offline profiles? [Completeness, Spec §FR-001..004, Data model]
- [ ] CHK002 - Is "secret-like label" defined with a concrete rule? [Clarity, Spec §FR-005]
- [ ] CHK003 - Is the length cut quantified? [Clarity, Spec §FR-006]
- [ ] CHK004 - Is it stated which profile the card names (assigned vs last result)? [Clarity, Spec §FR-010]

## Consistency

- [ ] CHK005 - Are the plan's redaction-based detection and the spec's FR-005 rule consistent? [Consistency, Plan §Summary, Research R2]
- [ ] CHK006 - Do the new optional fields and "existing fields keep their values" agree with the back-compat rule? [Consistency, Spec §FR-007, §FR-010]

## Acceptance and Coverage

- [ ] CHK007 - Is a planted reversion defined that makes `backlog.r8_250.ac01` fail? [Measurability, Spec §FR-008, Research R4]
- [ ] CHK008 - Are success criteria measurable as percentages or counts? [Measurability, Spec §SC-001..003]
- [ ] CHK009 - Is the "configured model differs from recorded model" case covered? [Edge Case, Spec §Edge Cases]

## Privacy and Dependencies

- [ ] CHK010 - Is it explicit that no key or credential is ever shown? [Security, Spec §FR-005, Input]
- [ ] CHK011 - Is the GUI panel wiring marked as a studio-window split? [Assumption, Spec §Notes]
- [ ] CHK012 - Are tests restricted to planted profiles and mocks? [Constraint, Spec §FR-009]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
