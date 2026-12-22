# Lint Requirements Quality Checklist: Theme bar count leaves out the upbeat (MG-1962)

**Purpose**: Unit tests for the requirements of the bar-sum rule change (reviewer-owned)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Is the condition under which a theme with an upbeat gets no bar-sum finding stated exactly? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the treatment of a theme whose whole length (upbeat included) fills whole bars specified? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the message and hint words for a still-warned pickup theme written out? [Completeness, Spec §Clarifications]
- [ ] CHK004 - Is the bar-line rule's expected result for the pickup example stated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "upbeat" defined by one source (the theme's PICKUP item) rather than the document PICKUP? [Clarity, Spec §Assumptions]
- [ ] CHK006 - Is "the length after the upbeat" defined in measurable units (whole notes against the bar length)? [Clarity, Data model]

## Requirement Consistency

- [ ] CHK007 - Do FR-002 and FR-004 together guarantee that no plan linted clean before gets a new warning? [Consistency, Spec §FR-002, §FR-004]
- [ ] CHK008 - Is the contract table consistent with the functional requirements for all four theme cases? [Consistency, contracts/lint-bar-sum.md]

## Acceptance Criteria Quality

- [ ] CHK009 - Are the success criteria counts (0, 0, 1 findings) tied to named example plans? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK010 - Is the planted fault defined so that the test fails when the upbeat is counted in the bars? [Measurability, Spec §FR-007, §Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are themes with their own METER and upbeats longer than a bar addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is the unchanged output of existing golden files named as a success criterion? [Coverage, Spec §SC-003]

## Non-Functional and Dependencies

- [ ] CHK013 - Are the Qt-free core and unchanged grammar, parser, compiler and codes stated as constraints? [Non-Functional, Spec §FR-006, Plan]
- [ ] CHK014 - Is the absence of any MG-750 fixer depending on the bar-sum message recorded? [Dependency, research.md R3]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
