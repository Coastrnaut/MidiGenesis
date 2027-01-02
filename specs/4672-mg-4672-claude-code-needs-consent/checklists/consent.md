# Consent Checklist: Claude Code can't go online before its consent

**Purpose**: Check that the requirements about consent and privacy are complete and clear
**Created**: 2027-01-01 | **Feature**: [spec.md](../spec.md). The boxes belong to an independent reader.

## Completeness and clarity

- [ ] CHK001 Is it defined what counts as a call, and what a start is that isn't one? [Clarity, Clarifications]
- [ ] CHK002 Is it said what a consent must fit: song, model, version and text? [Completeness, FR-001]
- [ ] CHK003 Is the consent of a batch named, and is it told apart from that of a song? [Clarity, FR-002]
- [ ] CHK004 Is the usage reading covered as something that goes online? [Completeness, FR-003]
- [ ] CHK005 Is every address of FR-004 written out with the expected refusal? [Clarity, FR-004]

## Coverage

- [ ] CHK006 Are a consent that was taken back and one for another model, version or text covered? [Coverage, US1 scenario 2]
- [ ] CHK007 Is the case covered in which the consent goes between Send and the start? [Edge Cases]
- [ ] CHK008 Is it said that the usage reading asks for the consent itself, and what happens when nobody set the question? [Coverage, Edge Cases]

## Consistency and measurability

- [ ] CHK009 Is the conflict with MG-139 ("zero network until switched on") settled, with its source? [Conflict, Clarifications]
- [ ] CHK010 Do FR-001 to FR-003 say plainly that they were built before this feature? [Consistency]
- [ ] CHK011 Can SC-001 to SC-003 be decided by counting? [Measurability]

## Notes

- A tick means that the reader finds the requirement well written. It doesn't mean that the code is right. The builder ticks nothing.
