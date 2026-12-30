# Dry Run Checklist: A dry run takes no run lock and reads no key ring

**Purpose**: Are the lock, the unread records and the words of the plan clearly required?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that a reviewer found the requirement well written. It doesn't mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all commands that have a dry run named? [Completeness, Spec §Words]
- [ ] CHK002 Are all live records listed that a dry run must not open? [Completeness, Spec §Words]
- [ ] CHK003 Is it required what the plan still holds? [Completeness, Spec §FR-003]
- [ ] CHK004 Are the limits listed that the run alone is compared with? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Is a real dry run told apart from a practice dry run and from a key check? [Clarity, Spec §Words]
- [ ] CHK006 Are the run lock and the money lock defined? [Clarity, Spec §Words]
- [ ] CHK007 Is the sentence about the amounts that were not read given word for word? [Clarity, contracts/dry-run-plan.md]

## Requirement Consistency

- [ ] CHK008 Is the change against MG-1127 FR-005 and MG-5239 FR-028 named, and who records it? [Consistency, Spec §Assumptions]
- [ ] CHK009 Is it consistent that the budget profile is read and its ledger isn't? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 Can SC-001 be measured without taking the real lock? [Measurability, Spec §SC-001]
- [ ] CHK011 Does each AC of the ledger have a requirement and a measure? [Traceability]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are both orders covered: the lane first, and the dry run first? [Coverage, Spec §US1]
- [ ] CHK013 Is a key check beside a dry run addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the file of cost records on a dry run addressed? [Edge Case, Spec §FR-008]
- [ ] CHK015 Is a share addressed that only the owner opens? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads the boxes and doesn't change them.
