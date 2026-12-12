# Import Requirements Checklist: MG-1600

**Purpose**: Check that the import requirements are complete and clear before implementation
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

`[x]` means the requirement text meets the criterion; it says nothing about the code.

- [ ] CHK001 Is it stated which step creates the song, so a shortcut around MGL is clearly wrong? [Clarity, Spec FR-001, FR-002]
- [ ] CHK002 Is every ABC notation listed as read, left out or refused? [Completeness, contracts/import.md]
- [ ] CHK003 Are the defaults for missing values (tempo, velocity, role, unit length) given for both formats? [Completeness, contracts/import.md]
- [ ] CHK004 Is the place named in a refusal defined for both formats? [Clarity, Spec FR-003]
- [ ] CHK005 Is it defined what is written to disk when an import is refused? [Coverage, Spec FR-006]
- [ ] CHK006 Are the bar rules (short first bar, split bars, short bars) free of contradictions between spec and contract? [Consistency]
- [ ] CHK007 Are the planted invalid inputs listed with the kind of code they must give? [Measurability, Spec SC-002]
- [ ] CHK008 Is a size limit stated? [Edge Case, Spec Edge Cases]
