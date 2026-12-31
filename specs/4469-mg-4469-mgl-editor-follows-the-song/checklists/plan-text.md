# Plan Text Checklist: The MGL editor shows the plan text of the song and branch in the window

**Purpose**: Check whether the requirements say completely and clearly which text belongs to which branch and what happens to text without a song
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It does not mean that the work is done. The writer ticks nothing.

## Requirement Completeness and Clarity

- [ ] CHK001 Is it stated for every way to another song or branch which text is shown? [Completeness, Spec §FR-001]
- [ ] CHK002 Is "writes nothing" spelled out (draft, version, unsaved mark)? [Clarity, Spec §FR-002]
- [ ] CHK003 Are all cases named in which a song doesn't take a text? [Completeness, Spec §FR-006, Edge Cases]
- [ ] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-008]
- [ ] CHK005 Are the exact words of the line and the button given, also for a screen reader? [Clarity, Contracts §words]

## Requirement Consistency

- [ ] CHK006 Do the rules for text without a place agree with those of MG-4467? [Consistency, Assumptions]
- [ ] CHK007 Is the empty editor on a branch without a text consistent with the state line about an accepted plan? [Consistency, Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK008 Is it specified what happens when the text of the old branch can't be stored? [Coverage, Spec §FR-003]
- [ ] CHK009 Is it specified which leftovers of the old text (dry run, confirmation, undo steps) end? [Coverage, Spec §FR-004]
- [ ] CHK010 Is it specified how long text without a place is kept, and what closing the window means for it? [Coverage, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 Can every success criterion be measured on the stored texts alone? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK012 Does each requirement have a planted fault that only its own test finds? [Measurability, Quickstart]
