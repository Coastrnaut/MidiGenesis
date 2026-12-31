# Refusal Wording Requirements Checklist: A locked track is named as the reason, with the step that unlocks it

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

- [x] CHK001 Are the exact words of each message and of the next step given? [Clarity, Spec §Clarifications]
- [x] CHK002 Is it defined which reason is named when several apply? [Clarity, Spec §FR-002, §Clarifications]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the cases that keep their words listed? [Completeness, Spec §SC-003, §Edge Cases]
- [x] CHK004 Do the rules for direct edits and for clicks agree on the code? [Consistency, Spec §FR-001, §FR-004]
- [x] CHK005 Is it stated that no lock becomes weaker and nothing in the song changes? [Coverage, Spec §FR-005]
- [x] CHK006 Is the case of a locked track that isn't active in focus mode covered? [Coverage, Spec §Clarifications]
