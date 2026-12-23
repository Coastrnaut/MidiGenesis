# Limits Checklist: A typed limit is stored when the typing is finished

**Purpose**: Do the requirements leave a moment in which a limit is looser than the person wants?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The author leaves every box open.

- [x] CHK001 Is every number field that limits money or sends named, with the way it is read? [Completeness, Spec §FR-001, §FR-007] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-007 says the list of ALL number fields is part of the feature. research.md lists the usage percents of the factory page but not the same two fields of the send window (src/gui/cli_send_preview.cpp:77 and :83, read onl) -> right on second look, reader GG F4 at ee62a33ccd (feat/mg-4379-lost-setting-is-no-permission, which holds the research.md rows), C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md
- [x] CHK002 Is "finished" defined so that two readers judge Enter, Tab, another field, another program and a message box alike? [Clarity, Spec §FR-002] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-002, Clarification 1; typed_limit.h does exactly that (window and popup reasons are held back).)
- [x] CHK003 Is it specified which limit holds for a request while a number is being typed, and do FR-003 and FR-004 agree? [Consistency, Spec §FR-003, §FR-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Clarification 2; FR-003 only for the page's own buttons; FR-004 follows.)
- [x] CHK004 Are an emptied field, a number out of range, a repeated number and a closed studio covered? [Edge Case, Spec §Edge Cases, §FR-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge cases 1-4, FR-005.)
- [x] CHK005 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: SC-001 4 of 4 keys, SC-002 6 of 6 fields, SC-003 0, SC-004.)
- [x] CHK006 Is it stated where MG-4379, MG-4318 and MG-4173 own a part of the behaviour? [Dependency, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Assumptions 1 and 2.)
- [x] CHK007 Are steps with the arrow keys and the mouse wheel named as unchanged? [Coverage, Spec §FR-006, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-006, Assumptions 4.)
- [x] CHK008 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: docs/guides/ai-composer.md:908-909 names it and is true of the code (setKeyboardTracking(false) on the six fields).)

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
