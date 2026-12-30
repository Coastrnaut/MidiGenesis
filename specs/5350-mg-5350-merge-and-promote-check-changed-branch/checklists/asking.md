# Asking Checklist: Merge from branch and Promote candidate on a changed branch

**Purpose**: Are the requirements for the question about a changed branch complete, clear and testable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader; `[x]` means that the requirement is written well enough, not that it is built.

## Completeness

- [ ] CHK001 Is it defined which version counts as seen, at first and after a yes, a No and equal content? [Completeness, Spec FR-001, Key Entities, data-model.md]
- [ ] CHK002 Is every text of the feature written down, with the case it belongs to? [Completeness, contracts/changed-branch.md]
- [ ] CHK003 Is it defined what is unchanged after a No, for all branches and for an unsaved edit? [Completeness, Spec FR-005]

## Clarity

- [ ] CHK004 Is it clear when the merge window asks at once and when the person has to look at new rows first? [Clarity, Spec FR-004, US3]
- [ ] CHK005 Is the reach clear: the active branch and not only main, and which other ways to promote or merge aren't covered? [Clarity, Clarifications, Assumptions]

## Consistency

- [ ] CHK006 Do the rules agree with those of Promote draft (MG-5308), and is each difference given with its reason? [Consistency, Spec FR-002, research.md R2, R6]
- [ ] CHK007 Do spec, contract and data model say the same about what a yes counts for? [Consistency, Spec FR-003]

## Coverage

- [ ] CHK008 Are the other cases addressed: more changes than fit, a new conflict, nothing left to take, a branch that goes on changing, a song open for reading only, an unsaved edit? [Coverage, Edge Cases]
- [ ] CHK009 Is it required that no question comes without need, also for new versions with the same content? [Coverage, Spec FR-006, SC-004]

## Measurability

- [ ] CHK010 Can each success criterion be decided from stored versions and the questions that came? [Measurability, SC-001 to SC-004]

## Notes

- Boxes are ticked one at a time from a written report of the independent reader, named with its sha256 (TICK-RULE).
