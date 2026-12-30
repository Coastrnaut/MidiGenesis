# Privacy Requirements Checklist: A recorded session keeps no output that holds a key

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

- [ ] CHK001 Is it defined exactly what counts as a key, and why the other known rules aren't used? [Clarity, Spec §Clarifications]
- [ ] CHK002 Are all three sources of kept bytes named? [Completeness, Spec §FR-001]
- [ ] CHK003 Is the effect on a replay stated, with no false match? [Coverage, Spec §Clarifications, §FR-005]
- [ ] CHK004 Is the home folder path named as open, without weakening MG-957 FR-007? [Consistency, Spec §Clarifications]
- [ ] CHK005 Are the places that aren't looked at named (scratch folder, working copies, older sessions, packed files)? [Edge Case, Spec §Edge Cases]
- [ ] CHK006 Is it stated that nothing repeats the value? [Privacy, Spec §FR-006]
