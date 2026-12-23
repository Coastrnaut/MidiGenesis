# Requirements Quality Checklist: MG-1564 roll interaction

**Purpose**: Check that the axis rule, the locked-note reach and the finding open are defined, bounded and testable.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Axis rule

- [ ] CHK001 Is the axis decision quantified (distance, tie rule) and fixed for the whole drag? [Clarity, Spec §Clarifications]
- [ ] CHK002 Is the relation to today's Shift constraint stated, including why it lets pitch drift? [Consistency, Spec §Clarifications]
- [ ] CHK003 Are the option's name, default and where it is kept specified? [Completeness, Spec §Clarifications, Contract]
- [ ] CHK004 Is a drag released before the axis distance addressed? [Edge Case, Spec §Edge Cases]

## Locked-note reach and refusals

- [ ] CHK005 Is "reach" defined for locked notes (order, status text, selection state)? [Clarity, Spec §Clarifications, Plan §Design 2]
- [ ] CHK006 Are the refusals for edit keys on a locked stop named by code, and consistent between spec and plan? [Consistency, Spec §Clarifications, Plan §Design 2]
- [ ] CHK007 Is the dense passage of the test described (bars, chord size, locked chord, late notes)? [Measurability, Spec §US2]
- [ ] CHK008 Is the change to the MG-419 cursor order named as a behaviour change with what a different ruling would need? [Assumption, Spec §Assumptions]

## Finding open

- [ ] CHK009 Is the track that becomes active specified for a finding on two tracks? [Clarity, Spec §Clarifications]
- [ ] CHK010 Is "scrolls to its bar" defined for a pair that does and does not fit the view? [Clarity, Plan §Design 3]
- [ ] CHK011 Are locked or hidden first-note tracks and missing notes covered? [Edge Case, Spec §Edge Cases, Plan §Design 3]

## Plants, user's way, cited ACs

- [ ] CHK012 Does each new test have a planted fault named with the scenario it must fail? [Measurability, Spec §US1-3]
- [ ] CHK013 Does each test go through the user's way rather than an internal call only? [Coverage, Spec §FR-004]
- [ ] CHK014 Is the cited test for AC-1/AC-2 named with its registration? [Traceability, Spec §What is there]
- [ ] CHK015 Are the existing tests that must keep passing listed? [Completeness, Spec §SC-002]
- [ ] CHK016 Is the proposed split stated with sizes against the 3-hour rule? [Assumption, Spec §Assumptions]

## Notes

- Items stay open for the reviewer.
