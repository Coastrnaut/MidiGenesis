# Network, Privacy and Spending Checklist: Live batch route to the Claude API

**Purpose**: Requirements quality for sending, collecting and paying for a batch
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written. It does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are the checks before every kind of contact, and their order, listed? [Completeness, Spec §FR-002]
- [x] CHK002 Is it stated what leaves the computer, and which filter and approval come first? [Completeness, Spec §FR-010, plan Constitution Check]
- [x] CHK003 Are the parts of a retention statement listed, with the rule for a missing one? [Completeness, Spec §FR-008]
- [x] CHK004 Is it stated which batch actions the window offers and which it does not? [Completeness, Spec §Out of scope]

## Requirement Clarity

- [x] CHK005 Is "definite refusal" defined by status, so that everything else falls under "uncertain"? [Clarity, Spec §FR-003]
- [x] CHK006 Is "the same address" defined as scheme, host and port? [Clarity, Spec §FR-005]
- [x] CHK007 Are the size limits given as numbers? [Clarity, Spec §FR-006]
- [x] CHK008 Is it clear which act of the person counts as acceptance? [Clarity, contract §Provider window]

## Requirement Consistency

- [x] CHK009 Do the booking rules agree with those of MG-1330? [Consistency, Spec §Clarifications, data-model]
- [x] CHK010 Does the offline default agree with showing an offer? [Consistency, Spec §FR-011]

## Scenario and Edge Case Coverage

- [x] CHK011 Are a lost, a late and an unreadable answer all covered? [Coverage, Spec §US2]
- [x] CHK012 Are consent withdrawn, key switched and address changed after sending covered? [Coverage, Spec §Edge Cases, §US3]
- [x] CHK013 Is it stated what happens to an open batch when the program closes? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Are results that came partly, twice or for unknown requests covered? [Coverage, Spec §US3]

## Acceptance Criteria Quality

- [x] CHK015 Does every success criterion name its test and the fault that must make it fail? [Measurability, Spec §SC-001..005]
- [x] CHK016 Is it stated what these tests cannot show about the real provider? [Assumption, Spec §Out of scope]
- [x] CHK017 Is the need for the owner's spend approval kept apart from the acceptance of this feature? [Clarity, Spec §Input]

## Notes

- `/speckit-implement` reads this file and does not change its marks.
- Reviewed 2026-12-21 against spec, plan, data model and contract. CHK004, CHK008 and CHK013 were not met at first: the spec
  now names the missing stop button, the send button as the acceptance, and the open batch of a closed program.
