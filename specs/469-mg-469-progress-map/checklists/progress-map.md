# Requirements Quality Checklist: MG-469 Progress map

**Purpose**: Reviewer-owned unit tests for the MG-469 requirements (honest status, approvals, no percent, access)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is
done. Generated unchecked; left for the lead. Defaults (autonomous run): depth standard, audience reviewer.

## Requirement Completeness

- [x] CHK001 - Is each of the six statuses defined by a rule over stored task states and moves? [Completeness, Spec §FR-003]
- [x] CHK002 - Is "approved" tied to the person's recorded approval rather than task success? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is cell coverage (region overlap and track scope) defined, including whole-song tasks and empty track lists? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the aggregation of several tasks in one cell specified with a precedence order? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "blocked" defined for chains (indirect prerequisites), not just the failing task? [Clarity, Spec §Clarifications]
- [x] CHK006 - Are section column bars stated in the same convention as task regions? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the "outside sections" column's appearance condition explicit? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Are status words and symbols consistent with the shared cue table of MG-467/468 (no shared symbols)? [Consistency, Spec §FR-009]
- [x] CHK009 - Does the map stay consistent with the MG-444 overlay's scope (separate view, unchanged)? [Consistency, Spec §Dependency]

## Acceptance Criteria Quality

- [x] CHK010 - Is the oracle in SC-001 independent of the map's own code? [Measurability, Spec §SC-001]
- [x] CHK011 - Is "no percent or estimate" measurable over every displayed text? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are no-workspace, no-session and unreadable-session outcomes specified? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Are cancelled tasks' treatment and reporting specified? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are tasks naming tracks absent from the song addressed? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Are keyboard navigation between cells and accessible cell text required? [Accessibility, Spec §FR-009, §SC-004]
- [x] CHK016 - Is colour never the only status cue? [Accessibility, Spec §FR-009]
- [x] CHK017 - Is the absence of writes and network access a stated requirement? [Security, Spec §FR-008]
- [x] CHK018 - Is a size bound stated for large sessions or songs? [Scale, Gap]

## Dependencies and Assumptions

- [x] CHK019 - Are dependencies on MG-357/358/359/360 documented? [Dependency, Spec §Dependency]
- [x] CHK020 - Is the precedence choice recorded as an assumption with its rationale? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; reads stored records only; panels undocked pending MG-481 integration
