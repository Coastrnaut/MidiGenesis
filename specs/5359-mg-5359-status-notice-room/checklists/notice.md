# Notice Room Checklist: The status bar keeps room for a short notice

**Purpose**: Check whether the requirements about the notice's room, stepping aside, coming back and accessibility are well written
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: This list belongs to the reviewer. `[x]` means that the reviewer found the requirement well written, not that the work is done.

## Room

- [x] CHK001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the room a notice may take given as a measurable amount? [Clarity, Spec §FR-001]
- [x] CHK002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it defined what "short" means, and what happens to a longer notice? [Clarity, Spec §Assumptions, Edge Cases]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the text sizes, the window width and the sentence for the measurement named? [Measurability, Spec §SC-001]

## Stepping aside

- [x] CHK004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the order of the fields complete, and is it said which fields never step aside? [Completeness, Spec §FR-003, US2 scenario 5]
- [x] CHK005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the exception for warnings stated wherever the order is? [Consistency, Spec §FR-003, Clarifications]
- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Does the rule agree with MG-535 FR-005 about the save status? [Consistency, Spec §FR-008]
- [x] CHK007 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it defined what happens when stepping aside is not enough? [Coverage, Spec §Edge Cases]

## Coming back

- [x] CHK008 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is every way back (end of the notice, ten seconds, focus) stated and measurable? [Completeness, Spec §FR-004, SC-002]
- [x] CHK009 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it clear that the short words stay as long as the notice while the fields aside do not? [Ambiguity, Spec §FR-004]
- [x] CHK010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is a new notice during the ten seconds covered? [Coverage, Spec §Edge Cases]

## Accessibility and stability

- [x] CHK011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are keyboard and screen reader requirements for a field aside defined? [Coverage, Spec §FR-005]
- [x] CHK012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the behaviour without a notice stated as "unchanged"? [Completeness, Spec §FR-006]
- [x] CHK013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is "settles" given as a number? [Clarity, Spec §FR-007]

## Notes

- The boxes stay open until an outside reader's report (tick rule).
