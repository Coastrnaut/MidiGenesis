# Privacy Wording Checklist: "Delete words" says where the same words remain

**Purpose**: Judge whether the requirements make a promise that the person can rely on when they share a song
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer who didn't write the spec finds the requirement well written. It doesn't mean that the code works.

## Requirement Completeness

- [ ] CHK001 Are all places named where the program itself copies the words of a request? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is it stated that archives made after the deletion contain the words? [Completeness, Spec §FR-001]
- [ ] CHK003 Is the part of the ledger entry that isn't built named, with the reason? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK004 Would a person without knowledge of the program understand "brief", "saved song plans" and "composer sessions"? [Clarity, Spec §FR-001]
- [ ] CHK005 Is "can" used where a copy is possible and not certain, and is that explained? [Clarity, Spec §Edge Cases, §Clarifications]

## Requirement Consistency

- [ ] CHK006 Do the question, the answer and the guide have to say the same? [Consistency, Spec §FR-004]
- [ ] CHK007 Is it clear that what is deleted doesn't change? [Consistency, Spec §FR-003, §SC-002]

## Acceptance Criteria Quality

- [ ] CHK008 Can SC-001 be decided by reading three texts? [Measurability, Spec §SC-001]

## Dependencies & Assumptions

- [ ] CHK009 Which public page names this behaviour, and does it change with this feature? [Completeness, Plan §Public pages]
