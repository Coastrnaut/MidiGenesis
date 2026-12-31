# Dry Run Checklist: A dry run takes no run lock and reads no key ring

**Purpose**: Are the lock, the unread records and the words of the plan clearly required?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that a reviewer found the requirement well written. It doesn't mean that the work is done.

## Requirement Completeness

- [x] CHK001 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Are all commands that have a dry run named? [Completeness, Spec §Words]
- [x] CHK002 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Are all live records listed that a dry run must not open? [Completeness, Spec §Words]
- [x] CHK003 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Is it required what the plan still holds? [Completeness, Spec §FR-003]
- [x] CHK004 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Are the limits listed that the run alone is compared with? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Is a real dry run told apart from a practice dry run and from a key check? [Clarity, Spec §Words]
- [x] CHK006 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Are the run lock and the money lock defined? [Clarity, Spec §Words]
- [x] CHK007 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Is the sentence about the amounts that were not read given word for word? [Clarity, contracts/dry-run-plan.md]

## Requirement Consistency

- [x] CHK008 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Is the change against MG-1127 FR-005 and MG-5239 FR-028 named, and who records it? [Consistency, Spec §Assumptions]
- [x] CHK009 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Is it consistent that the budget profile is read and its ledger isn't? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Can SC-001 be measured without taking the real lock? [Measurability, Spec §SC-001]
- [x] CHK011 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Does each AC of the ledger have a requirement and a measure? [Traceability]

## Scenario and Edge Case Coverage

- [x] CHK012 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Are both orders covered: the lane first, and the dry run first? [Coverage, Spec §US1]
- [x] CHK013 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Is a key check beside a dry run addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Is the file of cost records on a dry run addressed? [Edge Case, Spec §FR-008]
- [x] CHK015 (C:/GIT/MidiGenesis-tmp/closeout/reads-5229.md, read at b191181bb3) Is a share addressed that only the owner opens? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads the boxes and doesn't change them.
