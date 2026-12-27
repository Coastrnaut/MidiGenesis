# Requirements Quality Checklist: MG-1569 listening-note links

**Purpose**: Check that the note, its links and the reopen are defined and testable.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Note record

- [ ] CHK001 Are all fields of a listening note listed with their limits (pair, candidate, revision, bar range, text size)? [Completeness, Spec §FR-001, Data model]
- [ ] CHK002 Is the difference from the MG-503 annotation stated, and is it marked as our reading? [Clarity, Spec §Clarifications, Research R1]

## Links and their single source

- [ ] CHK003 Is each of the three links (request, answering edit, preference) defined in terms of an existing record? [Clarity, Spec §Assumptions, FR-002]
- [ ] CHK004 Is it stated where each link is stored and that none is stored twice? [Consistency, Plan §Design 2-3, Research R2]
- [ ] CHK005 Are a refused or failed request and several links from one note covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK006 Is the refusal named when a request or preference names a note of another task or none? [Completeness, Contract]

## Reopen at the source revision

- [ ] CHK007 Is "source revision" defined so that a later head move cannot change it? [Clarity, Spec §FR-003, Research R3]
- [ ] CHK008 Are the status texts for a reopen away from the head and for a missing revision given exactly? [Measurability, Contract]

## Privacy and person-only rule

- [ ] CHK009 Is it stated that only the person writes notes and what an agent's attempt gives? [Completeness, Spec §FR-005, Edge Cases]
- [ ] CHK010 Is it stated that notes reach a provider only when the person includes them? [Coverage, Spec §FR-004]

## Byte identity of old records

- [ ] CHK011 Is it stated that requests and preferences without a note keep their exact bytes? [Consistency, Plan §Summary, SC-002]
- [ ] CHK012 Is the change to the MG-511 comparison fingerprint named and bounded? [Dependency, Plan §Technical Context]

## Plant and user's way

- [ ] CHK013 Are both planted faults of the ledger (no links; reopen at head) named with the scenarios they must fail? [Measurability, Spec §US1 scenario 6]
- [ ] CHK014 Does the ledger test go through the compare dock as the musician uses it? [Coverage, Plan §Testing]

## Notes

- Items stay open for the reviewer.
