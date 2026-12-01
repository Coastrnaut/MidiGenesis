# Fault-injection Requirements Checklist: MG-560 Crash after candidate commit

**Purpose**: Reviewer-owned check of the quality of the MG-560 requirements (durable candidate boundary, visibility on
reopen, no paid regeneration, exactly-once, sensitivity, labelling).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. Generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are both durable candidate paths (provider receipt and role candidate) named with their kill instants? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is "appears on reopen" defined by concrete person-visible evidence for each path? [Completeness, Spec §Clarifications, §FR-002, §FR-005]
- [ ] CHK003 - Is "without paid regeneration" defined by countable evidence (transport attempts, retry offers, charged requests)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is the instant "immediately after the durable write, before UI refresh" defined unambiguously relative to the commit? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is "exactly once" stated for the role candidate, including kills before its commit (absent allowed)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK006 - Is the boundary with MG-559 (kill before the receipt's commit) consistent with this feature's expectations? [Consistency, Spec §Edge Cases]
- [ ] CHK007 - Is the inbox visibility rule (tasks waiting approval) consistent with the candidate store's own listing? [Consistency, Spec §Edge Cases, §FR-005]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-003 countable per kill point? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Are multi-transaction stores covered (every commit boundary, not only the last)? [Coverage, Spec §FR-001]
- [ ] CHK010 - Is the unchanged rest of the song (versions, locks) required after a candidate kill? [Coverage, Spec §FR-002, §FR-004]

## Non-Functional Requirements

- [ ] CHK011 - Are offline operation, scripted results and process-kill labelling stated? [Honesty, Spec §FR-007]

## Dependencies and Assumptions

- [ ] CHK012 - Are the reused authorities (receipt, candidate store, approval inbox, studio startup) named? [Dependency, Spec §Design basis]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
