# Write Errors Checklist: A file is reported as written only when it is

**Purpose**: Check that the requirements say clearly when a file counts as written and what a person is told otherwise
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Are all commands in scope named, with the second write of the theory fixtures? [Completeness, Clarifications]
- [x] CHK002 (g34d) Is the state of the wanted file after a failure specified for a new and for an older file? [Completeness, Spec §FR-002]
- [x] CHK003 (g34d) Are reading, copying and removing a mix file all covered? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 (g34d) Is "written" defined as confirmed by the system? [Clarity, Spec §FR-001]
- [x] CHK005 (g34d) Is it clear which code and exit code an error has? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 (g34d) Does "never replaced" for the provenance record agree with "an older file may be replaced" for the others? [Consistency, Spec §FR-002, §FR-004]
- [x] CHK007 (g34d) Is it stated what happens to finished files of a run that fails later? [Consistency, Spec Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 (g34d) Can all success criteria be measured without a full disk? [Measurability, Spec §SC-001, §SC-002, Assumptions]
- [x] CHK009 (g34d) Is "bytes unchanged" part of the requirements and the criteria? [Measurability, Spec §FR-006, §SC-003]

## Coverage and Limits

- [x] CHK010 (g34d) Is a mix that changes during the plan covered? [Edge Case, Spec §FR-005]
- [x] CHK011 (g34d) Is the limit of the promise for a power cut stated? [Assumption, Spec Assumptions]
- [x] CHK012 (g34d) Is it stated what an error may show about the person's folders? [Privacy, Spec §FR-007]
