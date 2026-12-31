# Asking Checklist: Merge from branch and Promote candidate on a changed branch

**Purpose**: Are the requirements for the question about a changed branch complete, clear and testable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader; `[x]` means that the requirement is written well enough, not that it is built.

## Completeness

- [x] CHK001 Is it defined which version counts as seen, at first and after a yes, a No and equal content? [Completeness, Spec FR-001, Key Entities, data-model.md]
- [x] CHK002 Is every text of the feature written down, with the case it belongs to? [Completeness, contracts/changed-branch.md]
- [x] CHK003 Is it defined what is unchanged after a No, for all branches and for an unsaved edit? [Completeness, Spec FR-005]

## Clarity

- [x] CHK004 Is it clear when the merge window asks at once and when the person has to look at new rows first? [Clarity, Spec FR-004, US3]
- [x] CHK005 Is the reach clear: the active branch and not only main, and which other ways to promote or merge aren't covered? [Clarity, Clarifications, Assumptions]

## Consistency

- [x] CHK006 Do the rules agree with those of Promote draft (MG-5308), and is each difference given with its reason? [Consistency, Spec FR-002, research.md R2, R6]
- [x] CHK007 Do spec, contract and data model say the same about what a yes counts for? [Consistency, Spec FR-003]

## Coverage

- [x] CHK008 Are the other cases addressed: more changes than fit, a new conflict, nothing left to take, a branch that goes on changing, a song open for reading only, an unsaved edit? [Coverage, Edge Cases]
- [x] CHK009 Is it required that no question comes without need, also for new versions with the same content? [Coverage, Spec FR-006, SC-004]

## Measurability

- [x] CHK010 Can each success criterion be decided from stored versions and the questions that came? [Measurability, SC-001 to SC-004]

## Notes

- Boxes are ticked one at a time from a written report of the independent reader, named with its sha256 (TICK-RULE).
- Source of the ticks: closeout/reads-5350.md, sha256 58ba9a5c912fcc3ee42f40223c95d6a52fc384eb840094f3303d6eb3ca92d9ab, read at 74ab9a70fe. After it, 214cfb483c worked the reader's M1, D1 and S1
  into the texts that CHK001, CHK002, CHK004, CHK005 and CHK007 look at.
- Second look at 37cdfc2d3e, in the same file (sha256 ac490c88d6cc8536ae055a38942eebd54c72990b4668ebc3c1653347677dcfb6): these five are met, CHK005 by the sentence of D1.
