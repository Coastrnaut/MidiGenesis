# Guides Checklist: Shipped examples and guides are true

**Purpose**: Tests whether the requirements on examples, texts and the lint finding are complete, clear and consistent
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: This checklist belongs to the reviewer. `[x]` means the reviewer found the requirement well written. It doesn't mean that work is done.

## Requirement Completeness

- [x] CHK001 Is it stated which files count as examples and which are left out, with the reason? [Completeness, Spec §Words used, §Assumptions]
- [x] CHK002 Are the features named on which an example's truth still depends? [Completeness, Spec §Assumptions]
- [x] CHK003 Are the message's parts listed (cadence, bar, reason, way out)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is "realised" defined? [Clarity, Spec §Words used]
- [x] CHK005 Is "the last chord sounds" expressed so that it can be decided by counting bars? [Clarity, Spec §FR-002]
- [x] CHK006 Is it stated which uses of the lint give the finding? [Clarity, Spec §FR-003, §Clarifications]

## Requirement Consistency

- [x] CHK007 Do FR-006 and FR-003 agree that compile's own message stays? [Consistency, Spec §FR-006]
- [x] CHK008 Does FR-007 agree with the shared version of MG-4839 and MG-4867? [Consistency, Spec §FR-007, §Assumptions] (ticked 2026-12-26: met, outside reader judge-gate10.md, section "MG-4837 and MG-4839 on main (f9c492b1d8)": spec.md line 33, FR-007, the Assumptions and T011 say the same; the spec folder is unchanged since f9c492b1d8)

## Scenario and Edge Case Coverage

- [x] CHK009 Is the case covered that a cadence depends on the seed? [Coverage, Spec §Clarifications]
- [x] CHK010 Is it excluded that one cadence is named twice? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 Can SC-001 to SC-003 each be decided by a count or a search? [Measurability, Spec §SC-001 to SC-003]

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
