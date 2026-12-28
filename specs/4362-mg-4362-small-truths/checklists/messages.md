# Messages Checklist: Small messages and records say what happened

**Purpose**: test whether the requirements for the eight small places are complete, clear and checkable
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement text good enough; it says nothing about built code.

## Requirement Completeness

- [x] CHK001 Does each of the eight places have its fault with file:line, its requirement, its test and its planted fault? [Completeness, Spec §Tests]
- [ ] CHK002 Are the words of every new or changed message given? [Completeness, contracts/messages.md]

## Requirement Clarity

- [ ] CHK003 Is "on the disk" defined as a successful OS flush before the provider call? [Clarity, Spec §FR-005, Clarifications Q3]
- [ ] CHK004 Is "spoke" defined by a count of calls, not by the asked role? [Clarity, Spec §FR-002]
- [x] CHK005 Is the reading "a ledger note answers US1 and US4" stated as the writer's, with who writes the note? [Clarity, Clarifications Q1]

## Requirement Consistency

- [ ] CHK006 Is the new audit field consistent with "the request hash does not change" and with old records? [Consistency, Spec §FR-006]
- [x] CHK007 Does the US7 message keep the parts of today's message that stay true (nothing started or sent, plan kept)? [Consistency, contracts/messages.md]

## Spending and safety

- [ ] CHK008 Is it stated that US5 changes only the order (durable line, then send) and no cap, key or resend rule? [Completeness, Constitution Check]
- [ ] CHK009 Is the open-send-after-power-cut case tied to the existing "uncertain, never resent" rule? [Edge Case, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [x] CHK010 Are a store that cannot be read, two settings different, and version-1 records each given an outcome? [Coverage, Spec §Edge Cases]

## Acceptance and Tests

- [x] CHK011 Can each story be built and checked alone, so a split by the lead is possible? [Measurability, plan §Complexity]

## Public pages

- [ ] CHK012 Which public page names this behaviour, and does it change with this feature? [Gap]

## Present design (added 2026-12-26)

- [x] CHK013 Is the striking of US5 stated with its reason, and with what proves that nothing is sent before the record is on the disk? [Completeness, Spec Â§Clarifications 2026-12-25]
- [x] CHK014 Are "spoke", "used" and the reason for not using an answer each defined, also for a dry run and for a thrown-away answer? [Clarity, Spec Â§FR-002, US2]
- [x] CHK015 Is it stated that no new field is stored for the replay message, and why? [Consistency, Spec Â§Clarifications 2026-12-25]
- [x] CHK016 Is it clear when a setting is named as the difference and when only as a possible cause, and do FR-006 and the grammar edge case agree? [Consistency, Spec Â§FR-006, Â§Edge Cases]
- [x] CHK017 Does the spec define what a record of before this feature says about the role? [Coverage, Spec Â§US2]

## Notes

- CHK003, CHK004, CHK006, CHK008 and CHK009 ask about the design of 2026-12-23. In their place: CHK013 for 003, 008 and 009; CHK014 for 004; CHK015 for 006. They are kept, because an item is never deleted or replaced.
