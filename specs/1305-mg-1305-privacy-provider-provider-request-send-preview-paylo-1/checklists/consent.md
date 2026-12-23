# Consent and Privacy Checklist: MG-1305

**Purpose**: Unit tests for the requirements on the send preview's field categories and the failure-notice handoff
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the full list of field categories named, with where each one goes? [Completeness, Spec §FR-001, Contract] (met: FR-001 names nine categories; contracts/field-categories.md gives where each goes)
- [x] CHK002 - Is it stated which failure codes offer the handoff and which do not? [Completeness, Spec §FR-004, §Clarifications] (met: FR-004 and Clarifications Q1 (payload and privacy refusals offer it; network, provider, budget do not))
- [x] CHK003 - Is the behaviour defined when the failing session is closed? [Completeness, Spec §FR-006, §US2 scenario 5] (met: FR-006 and US2 scenario 5 (told the session is closed, nothing opens))

## Requirement Clarity

- [x] CHK004 - Is "sent with a value" defined so the list never claims a value that is absent? [Clarity, Spec §Clarifications Q4, §FR-001] (met: Clarifications Q4 and FR-001: "none in this request")
- [x] CHK005 - Is "the session" defined without ambiguity? [Clarity, Spec §Clarifications Q2] (met: Clarifications Q2: the provider session named in the notice)
- [x] CHK006 - Is it clear where the list is shown, so the check reads what the musician reads? [Clarity, Spec §Clarifications Q3] (met: Clarifications Q3 and FR-001: in the rendered preview text the dialog shows)

## Requirement Consistency

- [x] CHK007 - Do the categories come from the same decision that builds the bytes (no second rule)? [Consistency, Spec §FR-002, Plan §Design 1-2] (met: FR-002 and plan Design 1-2 (same policy and report as the body))
- [x] CHK008 - Is the mismatch rule consistent with the existing approval of the exact bytes? [Consistency, Spec §FR-003, Plan §Code facts] (met: FR-003 and plan Code facts (MG-487 consume refuses payload.mismatch))
- [x] CHK009 - Is "one command, every entry point" consistent between the notice and the command search? [Consistency, Spec §FR-005, US2 scenario 2] (met: FR-005 and US2 scenario 2 (command search, menu, shortcut, notice run one command))

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-005 countable with seeded values and stand-ins? [Measurability, Spec §SC-001..005] (met: SC-001..SC-005 with seeded values, a planted mismatch and loopback stand-ins)
- [x] CHK011 - Are the two planted faults of the handoff (listed but not wired; wired but unreachable) each tied to a scenario? [Measurability, Spec §US2 scenarios 3-4] (met: US2 scenario 3 (listed, nothing behind) and scenario 4 (unreachable))

## Privacy and Consent

- [x] CHK012 - Is it stated that keys appear only as a category word, never as a value? [Privacy, Spec §Edge Cases] (met: Edge Cases fourth bullet)
- [x] CHK013 - Is it stated that the dialog opened from a notice sends nothing and keeps "Do not send" as default? [Consent, Spec §FR-007, §Edge Cases] (met: FR-007 and Edge Cases second bullet)
- [x] CHK014 - Is the kept request stated as in memory only? [Privacy, Spec §FR-006] (met: FR-006 (in memory only, never saved))
- [x] CHK015 - Are planted keys, no reading from storage and no logging stated for tests? [Privacy, Spec §FR-009] (met: FR-009)

## Scenario, Edge and Dependencies

- [x] CHK016 - Are non-payload failures, coalesced notices and policy-refused previews covered? [Coverage, Spec §Edge Cases, §US1 scenario 4] (met: Edge Cases first and third bullets; US1 scenario 4)
- [x] CHK017 - Is replay of stored projects and sharing choices stated? [Replay, Spec §FR-008] (met: FR-008)
- [x] CHK018 - Are the split parts and the reused passed features named? [Assumption, Spec §Assumptions, Plan §Summary] (met: Assumptions (MG-487, MG-400, MG-392, split) and plan Summary (MG-1305, MG-1305-gui))
