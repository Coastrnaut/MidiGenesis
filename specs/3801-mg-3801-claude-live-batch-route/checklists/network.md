# Network, Privacy and Spending Checklist: Live batch route to the Claude API

**Purpose**: Requirements quality for sending, collecting and paying for a batch
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written. It does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are the checks before every kind of contact, and their order, listed? [Completeness, Spec §FR-002]
- [ ] CHK002 Is it stated what leaves the computer, and which filter and approval come first? [Completeness, Spec §FR-010, plan Constitution Check]
- [ ] CHK003 Are the parts of a retention statement listed, with the rule for a missing one? [Completeness, Spec §FR-008]
- [ ] CHK004 Is it stated which batch actions the window offers and which it does not? [Completeness, Spec §Out of scope]

## Requirement Clarity

- [ ] CHK005 Is "definite refusal" defined by status, so that everything else falls under "uncertain"? [Clarity, Spec §FR-003]
- [ ] CHK006 Is "the same address" defined as scheme, host and port? [Clarity, Spec §FR-005]
- [ ] CHK007 Are the size limits given as numbers? [Clarity, Spec §FR-006]
- [ ] CHK008 Is it clear which act of the person counts as acceptance? [Clarity, contract §Provider window]

## Requirement Consistency

- [ ] CHK009 Do the booking rules agree with those of MG-1330? [Consistency, Spec §Clarifications, data-model]
- [ ] CHK010 Does the offline default agree with showing an offer? [Consistency, Spec §FR-011]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are a lost, a late and an unreadable answer all covered? [Coverage, Spec §US2]
- [ ] CHK012 Are consent withdrawn, key switched and address changed after sending covered? [Coverage, Spec §Edge Cases, §US3]
- [ ] CHK013 Is it stated what happens to an open batch when the program closes? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Are results that came partly, twice or for unknown requests covered? [Coverage, Spec §US3]

## Acceptance Criteria Quality

- [ ] CHK015 Does every success criterion name its test and the fault that must make it fail? [Measurability, Spec §SC-001..005]
- [ ] CHK016 Is it stated what these tests cannot show about the real provider? [Assumption, Spec §Out of scope]
- [ ] CHK017 Is the need for the owner's spend approval kept apart from the acceptance of this feature? [Clarity, Spec §Input]

## Notes

- `/speckit-implement` reads this file and does not change its marks.
