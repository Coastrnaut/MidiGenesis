# Limits Checklist: A typed limit is stored when the typing is finished

**Purpose**: Do the requirements leave a moment in which a limit is looser than the person wants?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The author leaves every box open.

- [ ] CHK001 Is every number field that limits money or sends named, with the way it is read? [Completeness, Spec §FR-001, §FR-007]
- [ ] CHK002 Is "finished" defined so that two readers judge Enter, Tab, another field, another program and a message box alike? [Clarity, Spec §FR-002]
- [ ] CHK003 Is it specified which limit holds for a request while a number is being typed, and do FR-003 and FR-004 agree? [Consistency, Spec §FR-003, §FR-004]
- [ ] CHK004 Are an emptied field, a number out of range, a repeated number and a closed studio covered? [Edge Case, Spec §Edge Cases, §FR-005]
- [ ] CHK005 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK006 Is it stated where MG-4379, MG-4318 and MG-4173 own a part of the behaviour? [Dependency, Spec §Assumptions]
- [ ] CHK007 Are steps with the arrow keys and the mouse wheel named as unchanged? [Coverage, Spec §FR-006, §Assumptions]
- [ ] CHK008 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
