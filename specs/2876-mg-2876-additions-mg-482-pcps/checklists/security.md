# Security and Consent Requirements Checklist: Failover destination checks (MG-2876)

**Purpose**: Review the quality of the requirements before implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is it stated that the failover request passes both the destination policy and the resolved-address check? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is "nothing sent" defined for a refused failover request, including the code returned? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the not-approved-destination case required to stop before any connection and any account switch? [Completeness, Spec §FR-003]
- [ ] CHK004 - Does the proof table name a test for every one of AC-2..AC-5? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "alternate connection" pinned to one path (the key-file account failover)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Are the "four classes" of AC-4 named? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are the expected request and lookup counts given per scenario? [Clarity, Spec §SC-001]

## Requirement Consistency

- [ ] CHK008 - Is the product seam described the same way in spec and plan (empty in the product, system lookup unchanged)? [Consistency, Spec §Clarifications]
- [ ] CHK009 - Do the edge cases agree with the existing failover rule (at most one request per account, no other provider)? [Consistency, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Is the failed-lookup case on the failover request covered? [Coverage, Spec §Edge Cases]
- [ ] CHK011 - Is the all-accounts-rejected case covered? [Coverage, Spec §Edge Cases]

## Non-Functional (Security, Privacy)

- [ ] CHK012 - Is it required that only fake keys and mock servers on this computer are used, with no real lookup? [Security, Spec §Assumptions]
- [ ] CHK013 - Is it stated that the failover rule itself is unchanged by this feature? [Security, Spec §Assumptions]
- [ ] CHK014 - Is a planted fault named whose detection proves the new test? [Security, Gap]

## Notes

- `/speckit-implement` reads these markers and does not change them.
