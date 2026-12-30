# Stop and Resume Checklist: A run of all entries can be stopped at every point and resumed

**Purpose**: Are the requirements for stopping, resuming and comparing complete, clear and measurable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader. `[x]` means that the requirement is well written, not that the code works.

## Completeness

- [ ] CHK001 Is it stated where the list of points comes from, and that none is left out? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it stated how a hole in that list is noticed? [Completeness, Spec §FR-002]
- [ ] CHK003 Is there a requirement for each part of the order: between records, torn record, nothing lost, nothing run twice? [Completeness, Spec §FR-003 to §FR-006]
- [ ] CHK004 Is it said what each retired test covered and what covers it now? [Completeness, research R1]

## Clarity

- [ ] CHK005 Is "finished" defined so that two readers would sort the same stopped run alike? [Clarity, Spec §Words]
- [ ] CHK006 Is "run twice" separated from the second start that is right? [Clarity, Spec §Clarifications, §FR-004]

## Consistency

- [ ] CHK007 Does the refusal before the plan is written agree with MG-4536, and with "every point is resumed"? [Consistency, Spec §FR-003, §SC-001]
- [ ] CHK008 Do the points, the states and the expected results agree between spec, data model and contract? [Consistency, data-model, contract]

## Coverage

- [ ] CHK009 Are a stop in a file, in an entry, while packing and in a resume each covered by a scenario? [Coverage, Spec §User Story 3]
- [ ] CHK010 Is it stated what isn't covered: stops between points, lost disk memory, several entries at once, registered runs? [Coverage, Spec §Assumptions]
- [ ] CHK011 Is it stated how the count of starts is shown to work without a planted fault in the program? [Coverage, Spec §FR-008, research R7]

## Measurability

- [ ] CHK012 Is the time limit a number, with what happens above it? [Measurability, Spec §FR-010, §SC-004]
- [ ] CHK013 Can each success criterion be read from the tests' output? [Measurability, Spec §SC-001 to §SC-004]

## Notes

- Ticked only from a reader's written report, named with its sha256 (TICK-RULE).
