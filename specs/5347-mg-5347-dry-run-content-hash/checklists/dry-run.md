# Dry Run Requirements Checklist: A dry run names the content hash that the real run stores

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

- [x] CHK001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it stated which hash of the answer is meant, in the result and in the frame? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it stated what a dry run leaves out and leaves unchanged? [Completeness, Spec §FR-003, §FR-005]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the changed behaviour at a refusal named? [Coverage, Spec §Clarifications, §FR-004]
- [x] CHK004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the condition of a fixed time for the private marks stated? [Edge Case, Spec §Edge Cases]
- [x] CHK005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it stated that no private content gets into a new hash, field or log? [Privacy, Spec §FR-007]
