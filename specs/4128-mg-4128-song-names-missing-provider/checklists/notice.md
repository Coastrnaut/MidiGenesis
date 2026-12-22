# Provider Notice Checklist: MG-4128

**Purpose**: Unit tests for the requirements of the recorded-provider notice
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement written well; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is it stated which recorded choice is read on opening (which branch)? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 Are the four parts of the notice (kind, address, model, identifier) and the action named? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all three places named (studio open, studio import, command line info and restore)? [Completeness, Spec §FR-002, FR-005, FR-006]
- [ ] CHK004 Is the damaged choice required in every place, with its code and without its text? [Completeness, Spec §FR-007]
- [ ] CHK005 Is the removal of a stale notice required? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK006 Is "set up here" defined? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is what the command line can and cannot say stated without a guess? [Clarity, Spec §FR-006, Edge Cases]
- [ ] CHK008 Is "key-like text" scoped to the fields it covers (kind, id, origin), as AC-5 says? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK009 Do SC-001 and FR-006 agree on what the command line says? [Consistency, Spec §SC-001, FR-006]
- [ ] CHK010 Does the action wording reuse the existing missing-profile wording, so there is one wording? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..005 counted (3 of 3 places, 0 connections, 0 refusals with planted text)? [Measurability, Spec §SC-001..005]
- [ ] CHK012 Are both planted faults (choice not read; raw kind text) named? [Acceptance Criteria, Spec §SC-005, US1 scenario 4]

## Privacy and Non-Functional

- [ ] CHK013 Is "nothing contacted, nothing switched, no setting changed" a requirement with a measure? [Security, Spec §FR-004, SC-002]
- [ ] CHK014 Is it stated that tests use made-up providers and no real key? [Security, Spec §Assumptions]
- [ ] CHK015 Is it required that a notice names only fields of a valid reference? [Security, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK016 Are no choice, offline, legacy project and another song opened covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is the song required to open in every case (missing, damaged)? [Coverage, Spec §FR-003, US3 scenario 1]
