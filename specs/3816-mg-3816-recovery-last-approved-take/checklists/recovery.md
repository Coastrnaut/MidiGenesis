# Recovery Take Requirements Quality Checklist: MG-3816

**Purpose**: Unit tests for the requirements on the approved take, the difference and the wording in the recovery question
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is it defined which versions count as an approved take and which do not? [Completeness, Clarifications]
- [x] CHK002 Are all facts that name the take listed (number, label, date and time)? [Completeness, Spec §FR-001]
- [x] CHK003 Are the words for every outcome given (take, no take, no change, unreadable)? [Completeness, contracts/recovery-take.md]

## Requirement Clarity and Consistency

- [x] CHK004 Is the counting of a moved note unambiguous? [Clarity, Clarifications]
- [x] CHK005 Are both limits numeric (1000 versions, 200 notes) and stated the same everywhere? [Consistency, Spec §FR-003, Edge Cases, contract]
- [x] CHK006 Do the other kinds of change in the contract match the data model? [Consistency, data-model.md]
- [x] CHK007 Is it clear when the comparison is made and when it is not? [Clarity, Spec §FR-008, Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK008 Is a take that was undone later covered? [Coverage, Edge Cases]
- [x] CHK009 Is a failure of the comparison covered without blocking recovery? [Coverage, Spec §FR-005, Edge Cases]
- [x] CHK010 Are changes that touch no note covered? [Coverage, Edge Cases]

## Acceptance Criteria and Non-Functional

- [x] CHK011 Can the exactness of the counts be measured independently? [Measurability, Spec §SC-001]
- [x] CHK012 Is "only reads" measurable? [Measurability, Spec §FR-006, §SC-002]
- [x] CHK013 Is it stated what must not be shown (paths, prompts, provider text)? [Privacy, contracts/recovery-take.md]

## Notes

- Reviewed 2026-12-21 by the feature agent before analyze: 13/13 met. CHK006 first failed (the contract named "tempo", the
  data model "song settings"); the contract was corrected.
