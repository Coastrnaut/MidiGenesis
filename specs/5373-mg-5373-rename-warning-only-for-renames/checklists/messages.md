# Messages Checklist: A warning about renamed parts only when a part was renamed

**Purpose**: Are the requirements for the warning and the help complete, clear and testable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader; `[x]` means that the requirement is written well enough, not that it is built.

## Completeness

- [ ] CHK001 Is it defined for every kind of edit (rename, replace, add in front, add at the end, remove, move) whether a warning is given? [Completeness, Spec FR-001, US1, US2]
- [ ] CHK002 Are the number of warnings and the names and their order defined? [Completeness, Spec FR-002]
- [ ] CHK003 Is every new text written down? [Completeness, contracts/messages.md]

## Clarity

- [ ] CHK004 Is it said why a part that was taken out and one that was added count as "renamed or replaced"? [Clarity, Clarifications, Edge Cases]
- [ ] CHK005 Is it clear what the stable mode keeps, what it doesn't keep, and from when it must be used? [Clarity, Spec FR-004]

## Consistency

- [ ] CHK006 Do the warning, the help and the command guide say the same about the stable mode? [Consistency, contracts/messages.md]
- [ ] CHK007 Is the border to MG-5374 (the windows) stated? [Consistency, Spec FR-006]

## Coverage

- [ ] CHK008 Are the cases without a base song, with the stable mode and with a refused compile addressed? [Coverage, Edge Cases]
- [ ] CHK009 Is it required that no note changes in either mode? [Coverage, Spec FR-005, SC-004]

## Measurability

- [ ] CHK010 Can each success criterion be decided from messages and files? [Measurability, SC-001 to SC-004]

## Notes

- Boxes are ticked one at a time from a written report of the independent reader, named with its sha256 (tick rule).
