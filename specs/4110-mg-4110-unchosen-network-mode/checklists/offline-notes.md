# Offline notes checklist: MG-4110

**Purpose**: Requirements quality for the unchosen network mode notes, storage rule, old route, restart and planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text met; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 Is the exact wording of both notes fixed in one place that the spec points to? [Clarity, Spec §FR-001, §FR-002] Note: Failed at first; FR-002 now points to contracts/notes.md, which holds both texts.
- [x] CHK002 Is "stored" defined, including a damaged stored value? [Clarity, Spec §Assumptions, §Edge Cases] Note: Assumptions: stored = the file holds a mode entry; Edge Cases: a damaged value counts as stored.
- [x] CHK003 Do the notes name Claude Code only, so they do not suggest the other providers go online? [Consistency, Spec §Clarifications] Note: FR-001 names Claude Code; the contract text says the other providers stay offline.

## Scenario Coverage

- [x] CHK004 Is the old route's behaviour after an update stated as unchanged until the person picks a mode? [Coverage, Spec §US3] Note: US3 scenario 2.
- [x] CHK005 Are both list kinds (approved hosts and LAN servers) and both edits (add and remove) covered? [Coverage, Spec §FR-004] Note: FR-004 names hosts and LAN servers, add and remove.
- [x] CHK006 Is the restart case stated for both the stored and the unstored state? [Coverage, Spec §FR-005] Note: FR-005: the mode survives and the notes follow the stored state after a restart (both states).
- [x] CHK007 Is it stated whether a stored mode can ever become unstored again? [Edge Case, Gap] Note: Gap at first; Edge Cases now say the studio never removes a stored mode.

## Acceptance Criteria Quality

- [x] CHK008 Does each ledger AC map to a story and a success criterion? [Traceability, Spec §Notes] Note: Failed at first (ACs mapped to stories only); a Traceability section now maps each AC to story, FR and SC.
- [x] CHK009 Is each planted fault named with the AC it must break? [Measurability, Spec §FR-006, plan §Planted faults] Note: FR-006 lists the three faults; plan.md names each with its AC.
- [x] CHK010 Is "nothing started" for the refused send measurable (a program-start count)? [Measurability, Spec §SC-002] Note: SC-002: 0 programs started.

## Added after the wording comparison with MG-4104

- [x] CHK011 Do the notes and MG-4104's refusal use the same names, with no clause that this feature makes untrue? [Consistency, Spec §FR-007] Note: failed at first (the refusal still said host and LAN changes store the mode shown); FR-007 and contracts/notes.md now hold all three texts.

## Notes

- Reviewed item by item: 10/10 after three spec edits; 11/11 after FR-007 (notes contract link, never unstored, traceability).
