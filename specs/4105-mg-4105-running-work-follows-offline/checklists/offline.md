# Offline-safety Requirements Checklist: Running work follows a network change (MG-4105)

**Purpose**: Unit tests for the requirements of MG-4105
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Completeness

- [x] CHK001 Are both leaks from MG-4071's inventory, (b) and (d), covered by a requirement? [Completeness, Spec §FR-001, FR-003] Note: FR-001 covers (b), FR-003 covers (d). (reader ae11, 2026-12-23: right)
- [x] CHK002 Is a send running at the moment of retirement covered? [Coverage, Spec §FR-004] Note: FR-004 and US2 scenario 2. (reader ae11, 2026-12-23: right)
- [x] CHK003 Is "no run going" stated? [Edge Case, Spec §US1 scenario 3] Note: US1 scenario 3. (reader ae11, 2026-12-23: right)

## Clarity and consistency

- [x] CHK004 Is "built with other settings" defined (stored network settings differ)? [Clarity, Spec §Clarifications] Note: Clarification 1. (reader ae11, 2026-12-23: right)
- [x] CHK005 Is the refusal named with a code and a message that says nothing was sent? [Clarity, Spec §FR-003] Note: FR-003 names route.api.retired and the message. (reader ae11, 2026-12-23: right)
- [x] CHK006 Is no-resend consistent with the project's rule (a stopped request is uncertain, not resent)? [Consistency, Spec §Clarifications] Note: Clarification 3 and FR-001. (reader ae11, 2026-12-23: right)

## Scope and measurability

- [x] CHK007 Are the parts not fixed named (another window's write, running factory batches)? [Scope, Spec §Edge Cases] Note: Edge Cases name both. (reader ae11, 2026-12-23: right)
- [x] CHK008 Are the success criteria counted (10 seconds, 0 requests, 1 of 1)? [Measurability, Spec §SC-001..SC-003] Note: SC-001..SC-003. (reader ae11, 2026-12-23: right)
- [x] CHK009 Are planted faults named for both parts? [Measurability, Spec §FR-005, SC-004] Note: FR-005 and SC-004: the retire not honoured; the run not ended. (reader ae11, 2026-12-23: right)
- [x] CHK010 Is the no-network, no-key test rule stated? [Security, Spec §FR-005] Note: FR-005: scripted mocks only, no key, no network. (reader ae11, 2026-12-23: right)

## Added by the second run (2026-12-22)

- [x] CHK011 Is the consent state after a cancelled run stated (kept as it was; the next run asks as today)? [Gap, Consent] Note: Failed at first; Edge Cases now state the grant is kept and the next run asks as today. (reader ae11, 2026-12-23: right)
- [x] CHK012 Is the status the person reads after the cancel specified? [Clarity, Spec §US1] Note: US1: the status says the network settings changed (the code prefixes "The network settings changed while the run was going."). (reader ae11, 2026-12-23: right)
- [x] CHK013 Is the AI song flow's own provider explicitly in or out of this id's scope? [Scope, Gap] Note: Failed at first; Edge Cases now put the AI song flow's provider out of scope (MG-4071 handles it). (reader ae11, 2026-12-23: right)
- [x] CHK014 Is the "uncertain, may be charged" wording for a request in flight stated? [Clarity, Spec §Clarifications] Note: Clarification 3: cancelled, uncertain, may be charged. (reader ae11, 2026-12-23: right)
- [x] CHK015 Is the retired refusal's message the same in the spec and the contract? [Consistency, Spec §FR-003, contracts/route-retired.md] Note: Failed at first (FR-003 shortened the text); FR-003 now quotes the contract text exactly. (reader ae11, 2026-12-23: right)

## Notes

- First run: 10/10 met. Second run: 15/15 after two spec edges and one FR-003 wording fix.
