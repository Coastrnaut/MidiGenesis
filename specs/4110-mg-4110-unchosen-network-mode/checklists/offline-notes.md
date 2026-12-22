# Offline notes checklist: MG-4110

**Purpose**: Requirements quality for the unchosen network mode notes, storage rule, old route, restart and planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text met; it does not mean the code is done.

## Requirement Clarity

- [ ] CHK001 Is the exact wording of both notes fixed in one place that the spec points to? [Clarity, Spec §FR-001, §FR-002]
- [ ] CHK002 Is "stored" defined, including a damaged stored value? [Clarity, Spec §Assumptions, §Edge Cases]
- [ ] CHK003 Do the notes name Claude Code only, so they do not suggest the other providers go online? [Consistency, Spec §Clarifications]

## Scenario Coverage

- [ ] CHK004 Is the old route's behaviour after an update stated as unchanged until the person picks a mode? [Coverage, Spec §US3]
- [ ] CHK005 Are both list kinds (approved hosts and LAN servers) and both edits (add and remove) covered? [Coverage, Spec §FR-004]
- [ ] CHK006 Is the restart case stated for both the stored and the unstored state? [Coverage, Spec §FR-005]
- [ ] CHK007 Is it stated whether a stored mode can ever become unstored again? [Edge Case, Gap]

## Acceptance Criteria Quality

- [ ] CHK008 Does each ledger AC map to a story and a success criterion? [Traceability, Spec §Notes]
- [ ] CHK009 Is each planted fault named with the AC it must break? [Measurability, Spec §FR-006, plan §Planted faults]
- [ ] CHK010 Is "nothing started" for the refused send measurable (a program-start count)? [Measurability, Spec §SC-002]

## Notes

- Reviewed item by item below the list once written.
