# Audit Check Requirements Checklist: MG-4643

**Purpose**: Test whether the requirements for the audit check are complete, clear and honest about false alarms, missed edits and limits
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written; it says nothing about the program. The boxes are
left open for the outside reader.

## Requirement Completeness

- [ ] CHK001 Is a result defined for every combination of row, chain value and build record? [Completeness, Spec §FR-001 to FR-003, data-model table]
- [ ] CHK002 Are both ways of removing records on purpose, the deletion and the copy without them, named with their result? [Completeness, Spec §FR-004]
- [ ] CHK003 Is it stated what the check writes and whether the stored format changes? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 Is the exact text for a song without chain values given, for one row and for several? [Clarity, Spec §FR-003]
- [ ] CHK005 Is it clear which row number is reported when there are several faults? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK006 Do FR-001 and FR-003 agree on when a row without a chain value is a problem? [Consistency, Spec §FR-001, §FR-003]
- [ ] CHK007 Is the change to MG-1718's result for a removed middle row stated, instead of left as a conflict? [Consistency, Spec §Clarifications]

## Edge Case Coverage

- [ ] CHK008 Are unreadable build records and a failed reading of all of them given separate results? [Coverage, Spec §Edge Cases]
- [ ] CHK009 Is a row number that is given a second time after a removal addressed? [Coverage, Spec §US2/AC2]

## Limits and Assumptions

- [ ] CHK010 Is it stated in words what the chain can't show, and that it has no secret key? [Honesty, Spec §FR-007]
- [ ] CHK011 Is the song from between MG-1718 and MG-2609 named as a case that can't be told from an older one? [Assumption, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK012 Can each success criterion be measured by counting planted songs? [Measurability, Spec §SC-001 to SC-004]
