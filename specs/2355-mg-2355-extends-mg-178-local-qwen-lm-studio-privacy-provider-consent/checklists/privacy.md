# Privacy Notice Checklist: who controls what the recipient keeps (MG-2355)

**Purpose**: Validate the requirements for the recipient, retention and role statements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the role wording specified for every recipient kind, including the test provider? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK002 - Is the placement of the role statement relative to the recipient and retention statements stated? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the single owner of the per-recipient wording named, so retention and role cannot drift apart? [Completeness, Spec §FR-002a]

## Requirement Clarity

- [x] CHK004 - Is "role" defined so it cannot be read as a MidiGenesis studio role? [Clarity, Spec §Assumptions]
- [x] CHK005 - Is "privacy notice" defined as one concrete place, with the other places that show retention text named as out of scope? [Clarity, Spec §FR-002a, Assumptions]

## Requirement Consistency

- [x] CHK006 - Does the role wording agree with the user guide's "Who controls it" column for each recipient? [Consistency, Spec §Context]
- [x] CHK007 - Are the spec, the contract table and the data model consistent on the statement id and its "not sent" mark? [Consistency, contracts/retention-control.md]

## Honesty of Claims

- [x] CHK008 - Does each role sentence claim only who controls the data, never how long it is kept or that it is deleted? [Honesty, Spec §FR-002]
- [x] CHK009 - Is it stated that MidiGenesis does not operate the local server or the remote server, without promising anything on their behalf? [Honesty, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK010 - Is the planted fault (notice without a role statement) named with the outcome it must produce? [Measurability, Spec §FR-006]
- [x] CHK011 - Are the success criteria countable (recipient kinds covered, planted faults caught, unchanged statements)? [Measurability, Spec §SC-001..003]

## Non-Functional

- [x] CHK012 - Is "no network, no file read" stated for building the notice? [Offline, Spec §FR-005]
- [x] CHK013 - Is "every existing statement keeps its text, id and order" stated as a requirement? [Consistency, Spec §FR-004]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
