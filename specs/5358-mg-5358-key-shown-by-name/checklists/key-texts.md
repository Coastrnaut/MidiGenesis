# Key Texts Checklist: The key is shown by its name, not by a number

**Purpose**: Are the requirements for the three texts complete, clear and safe for everything else?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that an independent reader confirmed the item in a written report; it doesn't mean that code is done.

## Requirement Completeness

- [ ] CHK001 Is every text that shows a key as a number listed, with today's and the new wording? [Completeness, Spec §The problem]
- [ ] CHK002 Is it stated which of the three texts a person can see today? [Completeness, Spec §The problem]
- [ ] CHK003 Is it stated where the old texts were searched for and where not? [Completeness, Research R1]

## Requirement Clarity

- [ ] CHK004 Is the exact form of each new text given? [Clarity, Spec §FR-001, §FR-002, §FR-003]
- [ ] CHK005 Is it clear which rule gives the name, and that MG-5353's change isn't part of this? [Clarity, Spec §FR-004, §Assumptions]

## Requirement Consistency

- [ ] CHK006 Do the examples in the table, the scenarios and SC-002 use the same names? [Consistency]
- [ ] CHK007 Does FR-005 agree with the clarification about `--json` and the later key changes? [Consistency, Spec §FR-005, §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 Can SC-001 to SC-003 each be measured by one test or one command? [Measurability, Spec §Success Criteria]

## Edge Case Coverage

- [ ] CHK009 Are other scales, six sharps or flats and a number outside 0 to 11 covered? [Edge Cases, Spec §Edge Cases]
- [ ] CHK010 Is it stated what happens to the passed feature MG-2277's contract line? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
