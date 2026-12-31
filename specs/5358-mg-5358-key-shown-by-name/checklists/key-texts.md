# Key Texts Checklist: The key is shown by its name, not by a number

**Purpose**: Are the requirements for the three texts complete, clear and safe for everything else?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that an independent reader confirmed the item in a written report; it doesn't mean that code is done.

## Requirement Completeness

- [x] CHK001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is every text that shows a key as a number listed, with today's and the new wording? [Completeness, Spec §The problem]
- [x] CHK002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it stated which of the three texts a person can see today? [Completeness, Spec §The problem]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it stated where the old texts were searched for and where not? [Completeness, Research R1]

## Requirement Clarity

- [x] CHK004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the exact form of each new text given? [Clarity, Spec §FR-001, §FR-002, §FR-003]
- [x] CHK005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it clear which rule gives the name, and that MG-5353's change isn't part of this? [Clarity, Spec §FR-004, §Assumptions]

## Requirement Consistency

- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Do the examples in the table, the scenarios and SC-002 use the same names? [Consistency]
- [x] CHK007 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Does FR-005 agree with the clarification about `--json` and the later key changes? [Consistency, Spec §FR-005, §Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Can SC-001 to SC-003 each be measured by one test or one command? [Measurability, Spec §Success Criteria]

## Edge Case Coverage

- [x] CHK009 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are other scales, six sharps or flats and a number outside 0 to 11 covered? [Edge Cases, Spec §Edge Cases]
- [x] CHK010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it stated what happens to the passed feature MG-2277's contract line? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
