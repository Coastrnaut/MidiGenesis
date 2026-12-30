# Accepting Checklist: Accept the candidate and Accept part on a changed branch

**Purpose**: Are the requirements for the question about a changed branch complete, clear and testable for the two ways to accept?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader; `[x]` means that the requirement is written well enough, not that it is built.

## Completeness

- [ ] CHK001 Is it defined which version counts as seen, for both ways, after a waiting edit and after a yes? [Completeness, Spec Key Entities, data-model.md]
- [ ] CHK002 Is every text of the feature written down, with the case it belongs to? [Completeness, contracts/accept-changed-branch.md]
- [ ] CHK003 Is it defined what is unchanged after a No and what the next press does? [Completeness, Spec FR-005, US1/AC3, US2/AC3]

## Clarity

- [ ] CHK004 Is it clear when Accept part goes on with a new preview and when the person has to look at it first? [Clarity, Spec FR-004, US3]
- [ ] CHK005 Is the reach clear, with the other ways to accept that aren't covered and the reason? [Clarity, Clarifications]

## Consistency

- [ ] CHK006 Do the rules agree with those of MG-5350, and is each difference given with its reason (version seen, question only when changed, the box)? [Consistency, research.md R1, R3, R5]
- [ ] CHK007 Do spec, contract and data model say the same about what a yes counts for? [Consistency, Spec FR-003]

## Coverage

- [ ] CHK008 Are the other cases addressed: an own edit before or after the preview, a conflict, nothing new to take, a closed window, another branch meanwhile, a song open for reading only? [Coverage, Edge Cases]
- [ ] CHK009 Is it required that no question comes without need, also for new versions with the same content? [Coverage, Spec FR-006, SC-004]
- [ ] CHK010 Is it said what happens when the newer change differs so much that the first yes no longer helps? [Coverage, Assumptions]

## Measurability

- [ ] CHK011 Can each success criterion be decided from stored versions and the questions that came? [Measurability, SC-001 to SC-004]

## Notes

- Boxes are ticked one at a time from a written report of the independent reader, named with its sha256 (TICK-RULE).
