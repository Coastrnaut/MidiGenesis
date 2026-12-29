# Write Errors Checklist: A file is reported as written only when it is

**Purpose**: Check that the requirements say clearly when a file counts as written and what a person is told otherwise
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all commands in scope named, with the second write of the theory fixtures? [Completeness, Clarifications]
- [ ] CHK002 Is the state of the wanted file after a failure specified for a new and for an older file? [Completeness, Spec §FR-002]
- [ ] CHK003 Are reading, copying and removing a mix file all covered? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is "written" defined as confirmed by the system? [Clarity, Spec §FR-001]
- [ ] CHK005 Is it clear which code and exit code an error has? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 Does "never replaced" for the provenance record agree with "an older file may be replaced" for the others? [Consistency, Spec §FR-002, §FR-004]
- [ ] CHK007 Is it stated what happens to finished files of a run that fails later? [Consistency, Spec Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 Can all success criteria be measured without a full disk? [Measurability, Spec §SC-001, §SC-002, Assumptions]
- [ ] CHK009 Is "bytes unchanged" part of the requirements and the criteria? [Measurability, Spec §FR-006, §SC-003]

## Coverage and Limits

- [ ] CHK010 Is a mix that changes during the plan covered? [Edge Case, Spec §FR-005]
- [ ] CHK011 Is the limit of the promise for a power cut stated? [Assumption, Spec Assumptions]
- [ ] CHK012 Is it stated what an error may show about the person's folders? [Privacy, Spec §FR-007]
