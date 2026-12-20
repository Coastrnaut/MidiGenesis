# Unsaved-Changes Requirements Quality Checklist: New asks before replacing

**Purpose**: Check that the File > New question requirements are complete, clear and testable before tasks
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text good enough; it does not mean the code is done.

## The three answers

- [ ] CHK001 - Is the result of each answer (Save, Discard, Cancel) stated separately? [Completeness, Spec §FR-002..FR-004]
- [ ] CHK002 - Is closing the question without an answer given a defined result? [Edge Case, Spec §FR-002]
- [ ] CHK003 - Is the status-line text after Cancel specified word for word? [Clarity, Spec §FR-002]
- [ ] CHK004 - Is it stated that Undo still recovers the earlier song after Discard? [Completeness, Spec §FR-003]

## Failure paths

- [ ] CHK005 - Is the outcome of a cancelled or failed save after choosing Save defined? [Exception Flow, Spec §FR-004]
- [ ] CHK006 - Is the untitled-song case (no file name yet) covered? [Edge Case, Spec §Edge Cases]

## Keyboard access

- [ ] CHK007 - Are the default button and the Escape answer specified? [Accessibility, Spec §FR-006]

## Scope

- [ ] CHK008 - Is the clean-song case (no question) stated? [Coverage, Spec §FR-005]
- [ ] CHK009 - Is the song-workspace path explicitly left unchanged? [Scope, Spec §FR-007]
- [ ] CHK010 - Are the other ways to start a song (wizard, start screen, open, import) explicitly in or out of scope? [Scope, Spec §Clarifications]
- [ ] CHK011 - Does the acceptance test name in the spec match the plan? [Traceability, Spec §SC-003, Plan]
