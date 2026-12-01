# Review Checklist: MG-569 Owner walkthrough protocol

**Purpose**: Reviewer audit of the requirements quality for the owner checklist (pending labels, feedback rules, no
participant study, references, privacy).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (lead) judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked.

## Requirement Completeness

- [ ] CHK001 - Are all four parts (audition, usability, accessibility, hardware/installation) and the preparation steps required with time estimates? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the required fields of every checklist item listed? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the empty state of the owner feedback section defined? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 - Are the allowed status values and their evidence conditions unambiguous? [Clarity, Spec §FR-004]
- [ ] CHK005 - Is "owner feedback" distinguished from a walkthrough record and from automated evidence? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK006 - Are the time estimates labelled as planning estimates rather than measurements? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK007 - Do the audition items stay consistent with MG-315 W8 instead of competing with it? [Consistency, Clarifications]
- [ ] CHK008 - Are record naming and fields consistent with the MG-315 and MG-540/MG-568 record rules? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK009 - Can "unperformed human work labelled pending" be checked objectively for every item? [Measurability, Spec §SC-002]
- [ ] CHK010 - Can "feedback only with date and source" be checked objectively? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is the case of missing hardware or tools (Narrator, FastPass, Hyper-V, MIDI device, GPU console) covered with `not performed (reason)`? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is a partially completed walkthrough addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the A/B panel's absence from the studio windows reflected in the audition item? [Assumption, Spec §Assumptions]

## Non-Functional Requirements

- [ ] CHK014 - Are privacy rules (no names, e-mail addresses, user-profile paths) stated for the document and records? [Non-Functional, Spec §FR-008]
- [ ] CHK015 - Is the "no human-participant study" decision and the n = 1 limitation stated? [Assumption, Spec §FR-009]
- [ ] CHK016 - Is it stated that provider use in the usability walkthrough (W6) stays under the existing consent and budget rules? [Gap]

## Dependencies and Assumptions

- [ ] CHK017 - Are the referenced documents and scripts required to exist and be checked? [Dependency, Spec §FR-003, §FR-008]
- [ ] CHK018 - Is the two-way link with the owner validation guide required? [Dependency, Spec §FR-007]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Left unchecked for the lead.
