# Privacy Requirements Checklist: A recorded session keeps no output that holds a key

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

- [x] CHK001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it defined exactly what counts as a key, and why the other known rules aren't used? [Clarity, Spec §Clarifications]
- [x] CHK002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are all three sources of kept bytes named? [Completeness, Spec §FR-001]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the effect on a replay stated, with no false match? [Coverage, Spec §Clarifications, §FR-005]
- [x] CHK004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the home folder path named as open, without weakening MG-957 FR-007? [Consistency, Spec §Clarifications]
- [x] CHK005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the places that aren't looked at named (scratch folder, working copies, older sessions, packed files)? [Edge Case, Spec §Edge Cases]
- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it stated that nothing repeats the value? [Privacy, Spec §FR-006]
