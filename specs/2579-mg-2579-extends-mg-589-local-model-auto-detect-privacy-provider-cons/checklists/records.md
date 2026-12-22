# Run Record Checklist: the local model instance that received the brief (MG-2579)

**Purpose**: Validate the requirements for the routed run record before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Is it specified which value identifies the receiving instance (server origin plus requested instance id)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the saved key name of the new field specified? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the refused routes (offline, missing profile, unavailable profile, no provider) each given a defined server value? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is "run record" defined as one concrete record? [Clarity, Spec §Assumptions]
- [ ] CHK005 - Is it stated whether the named server is the accepted address or one learned from the connection? [Clarity, Spec §Clarifications]

## Returned Model Honesty

- [ ] CHK006 - Is it stated that the returned id is kept exactly as reported and never copied from the request? [Honesty, Spec §FR-003]
- [ ] CHK007 - Is the value for an answer that names no model specified? [Edge Case, Spec §FR-003]

## Privacy

- [ ] CHK008 - Is it stated that the server text holds no path, user information, query or key? [Privacy, Spec §FR-004]
- [ ] CHK009 - Is "no network, scripted providers only" stated for the tests? [Offline, Spec §FR-005]

## Consistency

- [ ] CHK010 - Is it stated that existing record keys keep their names and values? [Consistency, Spec §FR-002]
- [ ] CHK011 - Are the spec, contract table and data model consistent on when the server value is empty? [Consistency, contracts/run-record.md]

## Acceptance Criteria Quality

- [ ] CHK012 - Is each test name tied to its requirements and to a named planted fault? [Measurability, Spec §FR-006]
- [ ] CHK013 - Are the ledger's other acceptance lines (unloaded entry, LM Studio preset) given an explicit disposition? [Scope, Spec §Scope notes]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
