# Rub and Syncopation Honesty Checklist: MG-2372 Extends MG-208 Bass specialist

**Purpose**: Requirements-quality review of the deliberate-rub and syncopated-kick additions
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement written well enough; it is not implementation status.

## Requirement Completeness

- [ ] CHK001 - Are all four refusal reasons for a named rub (unknown, unlocked, no kick, outside the window) stated? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the content a kept rub must preserve (start, pitch, length, velocity) listed? [Completeness, Spec §FR-004]
- [ ] CHK003 - Are the new finding codes and their severity named? [Completeness, Spec §FR-003, §FR-005]
- [ ] CHK004 - Is what happens to a candidate that loses a rub defined? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "near a kick" defined by reference to MG-208's own flam window rather than a new number? [Clarity, Spec §Assumptions]
- [ ] CHK006 - Is "off the beat" defined for every metre, including metre changes? [Clarity, Spec §FR-005, Clarifications]
- [ ] CHK007 - Is "meets" defined (exact common start)? [Clarity, Spec §Assumptions]
- [ ] CHK008 - Is the ranking formula stated with weights, the not-applicable value and rounding? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK009 - Is the rub rule consistent with MG-208's lock rule (rubs must already be locked, no new lock kind)? [Consistency, Spec §FR-002, §Assumptions]
- [ ] CHK010 - Do the syncopated term and MG-208's kick-alignment term stay separate without double redefinition? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Do the success criteria give exact counts for both fixtures and for the planted faults? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is byte identity with both options off required for findings, measures, JSON, candidates, scores and rationales? [Coverage, Spec §FR-007]
- [ ] CHK013 - Are the no-drum-track, duplicate-id, rub-outside-section and kick-moved cases covered? [Edge Case, Spec §Edge Cases]

## Non-Functional and Approval

- [ ] CHK014 - Is it stated that nothing changes until the person approves a staged proposal, and that the staged preview must not list the rub? [Coverage, Spec §FR-008, US1 scenario 3]
- [ ] CHK015 - Are "no provider call" and "role tools unchanged" stated? [Coverage, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
