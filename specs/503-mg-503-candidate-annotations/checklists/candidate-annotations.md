# Candidate Annotations Requirements Quality Checklist: MG-503

**Purpose**: Reviewer audit of the MG-503 requirements (person-owned notes, favourites, tags; survive restart; never mutate music; privacy; durability; accessibility; evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are all annotation fields (note, favourite, tags) with their limits enumerated? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is the stored form (versioned person record, latest wins) specified? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK003 - Are all read views (latest, history, per task, favourites, by tag) listed? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 - Is "do not mutate score" defined as a measurable list of untouched records? [Clarity, Spec §FR-004, §SC-002]
- [x] CHK005 - Are the tag normalization rules unambiguous (trim, lower case, unique, sorted, character set)? [Clarity, Spec §FR-002]
- [x] CHK006 - Is the meaning of "clear" and its privacy limits stated to the person? [Clarity, Spec §FR-006, §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is the privacy rule (never in role context or payload) consistent with the explicit inclusion path of MG-505? [Consistency, Spec §FR-007]
- [x] CHK008 - Is archive inclusion consistent with "never sent anywhere"? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK009 - Is "survive restart" demonstrated on a real song file as well as in memory, including read-only? [Measurability, Spec §SC-001, §Clarifications]
- [x] CHK010 - Is the privacy check measurable (zero annotation text in the task's role context)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are non-person actors, unknown candidates and read-only workspaces covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is the idempotent repeat (identical content) defined? [Edge Case, Spec §FR-003]
- [x] CHK013 - Is the handling of damaged stored annotation records specified? [Gap]

## Non-Functional Requirements

- [x] CHK014 - Are no-network and no-credential requirements stated? [Security, Spec §NFR-001, §NFR-002]
- [x] CHK015 - Are keyboard access and spoken names required for the panel? [Accessibility, Spec §FR-008, §SC-005]

## Dependencies, Regression and Evidence

- [x] CHK016 - Are candidate storage, role context and approval named as unchanged with their tests as regression proof? [Regression, Spec §Assumptions]
- [x] CHK017 - Is lock/revision invariance explicitly covered (no version, head or lock change)? [Coverage, Spec §FR-004]

## Notes

- Agent review pass 2026-12-01: CHK013 resolved in the contract (orch.annotation.record for damaged records). Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured metrics with uncertainty, no aggregate score; mock providers only; panels undocked pending MG-511 journey
