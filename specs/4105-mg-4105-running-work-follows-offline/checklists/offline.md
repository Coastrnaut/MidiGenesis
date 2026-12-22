# Offline-safety Requirements Checklist: Running work follows a network change (MG-4105)

**Purpose**: Unit tests for the requirements of MG-4105
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Completeness

- [ ] CHK001 Are both leaks from MG-4071's inventory, (b) and (d), covered by a requirement? [Completeness, Spec §FR-001, FR-003]
- [ ] CHK002 Is a send running at the moment of retirement covered? [Coverage, Spec §FR-004]
- [ ] CHK003 Is "no run going" stated? [Edge Case, Spec §US1 scenario 3]

## Clarity and consistency

- [ ] CHK004 Is "built with other settings" defined (stored network settings differ)? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is the refusal named with a code and a message that says nothing was sent? [Clarity, Spec §FR-003]
- [ ] CHK006 Is no-resend consistent with the project's rule (a stopped request is uncertain, not resent)? [Consistency, Spec §Clarifications]

## Scope and measurability

- [ ] CHK007 Are the parts not fixed named (another window's write, running factory batches)? [Scope, Spec §Edge Cases]
- [ ] CHK008 Are the success criteria counted (10 seconds, 0 requests, 1 of 1)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK009 Are planted faults named for both parts? [Measurability, Spec §FR-005, SC-004]
- [ ] CHK010 Is the no-network, no-key test rule stated? [Security, Spec §FR-005]

## Notes

- Reviewed item by item before tasks.
