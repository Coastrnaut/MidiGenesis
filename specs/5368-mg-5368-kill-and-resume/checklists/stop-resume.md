# Stop and Resume Checklist: A run of all entries can be stopped at every point and resumed

**Purpose**: Are the requirements for stopping, resuming and comparing complete, clear and measurable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader. `[x]` means that the requirement is well written, not that the code works.

## Completeness

- [x] CHK001 Is it stated where the list of points comes from, and that none is left out? [Completeness, Spec §FR-001]
- [x] CHK002 Is it stated how a hole in that list is noticed? [Completeness, Spec §FR-002]
- [x] CHK003 Is there a requirement for each part of the order: between records, torn record, nothing lost, nothing run twice? [Completeness, Spec §FR-003 to §FR-006]
- [x] CHK004 Is it said what each retired test covered and what covers it now? [Completeness, research R1]

## Clarity

- [x] CHK005 Is "finished" defined so that two readers would sort the same stopped run alike? [Clarity, Spec §Words]
- [x] CHK006 Is "run twice" separated from the second start that is right? [Clarity, Spec §Clarifications, §FR-004]

## Consistency

- [x] CHK007 Does the refusal before the plan is written agree with MG-4536, and with "every point is resumed"? [Consistency, Spec §FR-003, §SC-001]
- [x] CHK008 Do the points, the states and the expected results agree between spec, data model and contract? [Consistency, data-model, contract]

## Coverage

- [x] CHK009 Are a stop in a file, in an entry, while packing and in a resume each covered by a scenario? [Coverage, Spec §User Story 3]
- [x] CHK010 Is it stated what isn't covered: stops between points, lost disk memory, several entries at once, registered runs? [Coverage, Spec §Assumptions]
- [x] CHK011 Is it stated how the count of starts is shown to work without a planted fault in the program? [Coverage, Spec §FR-008, research R7]

## Measurability

- [x] CHK012 Is the time limit a number, with what happens above it? [Measurability, Spec §FR-010, §SC-004]
- [x] CHK013 Can each success criterion be read from the tests' output? [Measurability, Spec §SC-001 to §SC-004]

## Notes

- Ticked only from a reader's written report, named with its sha256 (TICK-RULE).
- Source of the ticks: reads-5368.md, sha256 52d0cc1ca0bcb26d4a1aea6eb9dc557a871e633f003d22cfb5850c5e8807378f, read at d7ffe486ae. CHK002, CHK003, CHK004, CHK005,
  CHK008, CHK012 and CHK013 come from the second look at d403317a13 (the same file, now sha256 de758ce6d561a4b2531ab272901c6044529064d1817445a6a993703e16056376).
