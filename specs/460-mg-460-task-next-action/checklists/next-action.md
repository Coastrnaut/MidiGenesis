# Next Action Requirements Checklist: MG-460 Task next action

**Purpose**: Reviewer audit of requirement quality for the next action derived from the DAG and honest status
(standard depth, lead review before gating).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [ ] CHK001 - Is every next-action kind enumerated with its condition and whether it is the person's step? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the precedence among simultaneous conditions fully ordered? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the content of a waiting reason (each unfinished prerequisite and its state) specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "next unfinished task" defined by the DAG readiness rule and a stated order? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK005 - Is "done" defined (final states) so counts are unambiguous? [Clarity, Spec §Assumptions]
- [ ] CHK006 - Is "no invented ETA/progress" stated as a concrete prohibition (percentage, bar, time estimate)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK007 - Is the precedence consistent with the MG-459 run controls (resume and start)? [Consistency, Spec §FR-003]
- [ ] CHK008 - Is the collaborative milestone rule consistent with MG-368 (only open milestones start)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 - Can SC-002 be checked against an independent oracle (the readiness report)? [Measurability, Spec §SC-002]
- [ ] CHK010 - Is SC-004 (no writes by reading) measurable by record counts? [Measurability, Spec §SC-004]

## Scenario Coverage

- [ ] CHK011 - Are closed sessions, finished sessions and reopened sessions covered? [Coverage, Spec §US1, Edge Cases]
- [ ] CHK012 - Are requests with unknown outcome covered with the possible-charge note? [Coverage, Spec §US1-4]
- [ ] CHK013 - Is the case "ready tasks while the run is not running" specified? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK014 - Is the person's step marked in text (not color) and readable by assistive technology? [Accessibility, Spec §FR-008]
- [ ] CHK015 - Is the read-only nature of the computation required (no writes, sends or starts)? [Coverage, Spec §FR-007]

## Dependencies & Assumptions

- [ ] CHK016 - Are the reused authorities (MG-358 readiness, MG-367/368 decisions, MG-341, MG-459) named? [Dependency, Spec §Design basis]

## Notes

- Items left unchecked for the lead.
