# Brief Form Requirements Checklist: MG-1968

**Purpose**: Unit tests for the requirements of the brief form check
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Completeness

- [ ] CHK001 - Are all five fields of AC-2 (key, tempo, metre, section count, length) given a rule? [Spec §FR-002..FR-006]
- [ ] CHK002 - Is the input format with every field and its error codes specified? [Spec §FR-001, Clarifications, Contract]

## Clarity

- [ ] CHK003 - Is "exactly" defined for tempo (MIDI resolution) and for key (mode aliases)? [Spec §FR-003, Clarifications]
- [ ] CHK004 - Is "length" defined (start to the song's end, through its tempo map)? [Clarifications]
- [ ] CHK005 - Is the default tolerance quantified? [Spec §FR-006]

## Consistency

- [ ] CHK006 - Do field names, order and statuses match between spec, data model and contract? [Consistency]
- [ ] CHK007 - Is the metre rule (every metre) consistent between the edge cases and FR-004? [Consistency]

## Acceptance Criteria

- [ ] CHK008 - Does the test's fail case (a wrong metre passes) map to FR-004 and SC-002? [Traceability]
- [ ] CHK009 - Can each SC be checked on planted songs without listening? [Measurability]

## Edge Cases

- [ ] CHK010 - Are undeclared key or tempo, later tempo changes and refused brief forms covered? [Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK011 - Is the relation to the notes-only key verdict (MG-1054) and to brief/1 stated? [Assumptions, Research]
