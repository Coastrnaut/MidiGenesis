# Promotion Safety Checklist: A rejected proposal stays rejected at every door

**Purpose**: Check the quality of the requirements for rejection records, the doors of promotion and the withdrawal
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to its reviewer. `[x]` means that the reviewer finds the requirement well written; it does not
mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all doors through which a version can get into the song named? [Completeness, Spec §US1]
- [ ] CHK002 Are all ways of rejecting a version named, with older programs? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it specified what a refusal may store in the song? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 Is it clear which decision counts when a version has several? [Clarity, Spec §FR-002]
- [ ] CHK005 Is "promotion" set apart from an ordinary merge? [Clarity, Spec §Assumptions]
- [ ] CHK006 Are the refusal's code and message given word for word? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK007 Do the rules for the list, the window's list and the promotion check agree on the newest decision? [Consistency, Spec §FR-004, §FR-005]
- [ ] CHK008 Is "accepted stays accepted" consistent with withdrawing a rejection? [Consistency, Spec §FR-004, §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK009 Is a damaged rejection record covered for both the check and the lists? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is a crash between the two records covered? [Recovery, Spec §Edge Cases]
- [ ] CHK011 Is a dry run covered? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 Can the count of refused combinations be measured? [Measurability, Spec §SC-001]

## Dependencies & Assumptions

- [ ] CHK013 Is the missing command for withdrawing a rejection written down? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this list and does not change its marks.
