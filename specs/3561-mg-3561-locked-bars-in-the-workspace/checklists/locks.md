# Locks Checklist: MG-3561 locked bars in the song workspace

**Purpose**: Are the requirements about refusing, going back and sections of one name complete and clear?
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement text was found good enough, not that code exists. Evaluated by the feature agent under the project rule "review checklists before implement".

## Which changes are refused

- [ ] CHK001 Is every kind of stored change put on one side, refused or never refused? [Completeness, Spec FR-001, FR-003]
- [ ] CHK002 Is "heard differently" defined without reading another paper's code? [Clarity, Spec introduction]
- [ ] CHK003 Are the places that check ahead of the workspace listed? [Completeness, Spec FR-002]
- [ ] CHK004 Is it said what must not be left behind by a refusal? [Measurability, Spec FR-002, SC-001]
- [ ] CHK005 Is it said what happens to refusals that exist today? [Consistency, Spec FR-004a]
- [ ] CHK006 Is the case of locks that can't be read covered? [Edge case]

## Going back

- [ ] CHK007 Are undo, redo, restore and opening covered for a project that already holds such a change? [Coverage, Spec US2, SC-002]
- [ ] CHK008 Is the side of a merge decided and the reason given? [Ambiguity, Clarifications]
- [ ] CHK009 Is the way "unlock, change, lock" described as separate steps, in line with the rule that a lock change holds no content? [Consistency, Spec FR-004, FR-006]
- [ ] CHK010 Is a change by a role, which can't unlock, told something it can do? [Gap]

## Sections of one name

- [ ] CHK011 Is the form of a place given exactly, with the number the bars start from? [Clarity, Spec FR-007]
- [ ] CHK012 Is it defined what happens when the form fits a real name, no section, or two at one bar? [Edge case]
- [ ] CHK013 Is the order "only the name fits one section: as today" stated, so that nothing changes for most songs? [Consistency]
- [ ] CHK014 Are places left unchanged named, with a reason? [Scope, Assumptions]

## Unchanged songs

- [ ] CHK015 Can "same versions and fingerprints" be checked by someone else? [Measurability, Spec SC-003]
- [ ] CHK016 Are tests whose expectation changes asked for and listed? [Gap]
