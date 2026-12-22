# Consent and Privacy Checklist: MG-1305

**Purpose**: Unit tests for the requirements on the send preview's field categories and the failure-notice handoff
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is the full list of field categories named, with where each one goes? [Completeness, Spec §FR-001, Contract]
- [ ] CHK002 - Is it stated which failure codes offer the handoff and which do not? [Completeness, Spec §FR-004, §Clarifications]
- [ ] CHK003 - Is the behaviour defined when the failing session is closed? [Completeness, Spec §FR-006, §US2 scenario 5]

## Requirement Clarity

- [ ] CHK004 - Is "sent with a value" defined so the list never claims a value that is absent? [Clarity, Spec §Clarifications Q4, §FR-001]
- [ ] CHK005 - Is "the session" defined without ambiguity? [Clarity, Spec §Clarifications Q2]
- [ ] CHK006 - Is it clear where the list is shown, so the check reads what the musician reads? [Clarity, Spec §Clarifications Q3]

## Requirement Consistency

- [ ] CHK007 - Do the categories come from the same decision that builds the bytes (no second rule)? [Consistency, Spec §FR-002, Plan §Design 1-2]
- [ ] CHK008 - Is the mismatch rule consistent with the existing approval of the exact bytes? [Consistency, Spec §FR-003, Plan §Code facts]
- [ ] CHK009 - Is "one command, every entry point" consistent between the notice and the command search? [Consistency, Spec §FR-005, US2 scenario 2]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..SC-005 countable with seeded values and stand-ins? [Measurability, Spec §SC-001..005]
- [ ] CHK011 - Are the two planted faults of the handoff (listed but not wired; wired but unreachable) each tied to a scenario? [Measurability, Spec §US2 scenarios 3-4]

## Privacy and Consent

- [ ] CHK012 - Is it stated that keys appear only as a category word, never as a value? [Privacy, Spec §Edge Cases]
- [ ] CHK013 - Is it stated that the dialog opened from a notice sends nothing and keeps "Do not send" as default? [Consent, Spec §FR-007, §Edge Cases]
- [ ] CHK014 - Is the kept request stated as in memory only? [Privacy, Spec §FR-006]
- [ ] CHK015 - Are planted keys, no reading from storage and no logging stated for tests? [Privacy, Spec §FR-009]

## Scenario, Edge and Dependencies

- [ ] CHK016 - Are non-payload failures, coalesced notices and policy-refused previews covered? [Coverage, Spec §Edge Cases, §US1 scenario 4]
- [ ] CHK017 - Is replay of stored projects and sharing choices stated? [Replay, Spec §FR-008]
- [ ] CHK018 - Are the split parts and the reused passed features named? [Assumption, Spec §Assumptions, Plan §Summary]
