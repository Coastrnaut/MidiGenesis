# Archive Estimate Requirements Checklist: MG-1629

**Purpose**: Unit tests for the requirements on the archive size estimate
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all parts of an archive named for the breakdown? [Completeness, Spec §FR-002]
- [ ] CHK002 Is "dominate" defined with a measurable rule and a fallback? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK003 Is the accuracy of the estimate quantified? [Clarity, Spec §SC-001]
- [ ] CHK004 Is it stated where the musician gets the estimate (dry run, real export, window)? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK005 Do "nothing is written" (FR-001) and "the real export reports the estimate" agree? [Consistency, Spec §FR-001, Clarifications]
- [ ] CHK006 Is the attached-file scenario consistent with what the studio export can attach? [Consistency, Scenario 1, Assumptions]

## Scenario and Edge Coverage

- [ ] CHK007 Are left-out content, the compact form and listening copies off covered? [Coverage, Edge Cases, §FR-004]
- [ ] CHK008 Is an unreadable attached file covered? [Coverage, Edge Cases]

## Dependencies and Constraints

- [ ] CHK009 Is it stated that the archive and its manifest stay unchanged? [Assumption, Spec §FR-005]
- [ ] CHK010 Are song kinds, offline, no spend, no metric rows and no transcript reads stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
