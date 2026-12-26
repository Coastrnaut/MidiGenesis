# Lost Work Checklist: Songs in no index block the removal of a worktree

**Purpose**: Do the requirements leave no way in which a removal deletes a song without a word?
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the outside judge finds the requirement well written (report of 2026-12-25 on 4cb6e1dc69, `judge-uncertain/4730.md`, "Boxes: lost-work.md"). The writer ticks nothing
else. The open ones were repaired after that report and wait for the judge's second reading.

## Requirement Completeness

- [ ] CHK001 Are all endings of song files named, with letter case? [Completeness, Spec §Words]
- [x] CHK002 Is every place that removes a worktree listed with what changes there? [Completeness, Spec §Facts]
- [ ] CHK003 Is the removal of build folders covered? [Completeness, Spec §FR-010, contract "Test output folders"]
- [x] CHK004 Is a removal typed by hand dealt with, or named as outside? [Gap, Spec §Assumptions]

## Requirement Clarity

- [x] CHK005 Is "in the backup" exact: path, size and hash? [Clarity, Spec §FR-002]
- [ ] CHK006 Is "in Git" exact, also for changed files? [Clarity, Spec §Words, §Clarifications]

## Requirement Consistency

- [ ] CHK007 Is it clear which rows of MG-1836's contract still hold? [Consistency, Spec §FR-007]
- [ ] CHK008 Does the refusal for closed folders agree with the rule that nothing in them is named? [Consistency, Spec §FR-004, §FR-005]

## Edge Case Coverage

- [ ] CHK009 Are unreadable folders, links and long paths decided? [Edge Case, Spec §FR-006, §Edge Cases]
- [x] CHK010 Is the time between check and removal stated honestly? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Is the cost of test songs in build folders stated? [Assumption, Plan §Risks]

## Measurability

- [x] CHK012 Can "never opened" be measured? [Measurability, Spec §SC-002]
- [x] CHK013 Has every acceptance scenario a test and a planted fault? [Measurability, Spec §Tests and planted faults]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
