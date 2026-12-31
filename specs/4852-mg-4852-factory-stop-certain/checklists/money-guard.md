# Money Guard Checklist: Stop, Pause and Resume in the factory windows are certain

**Purpose**: Requirements-quality review of the stop certainty before paid sends
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement well written; it says nothing about the code. The builder
leaves every item open for an outside judge.

## Requirement Completeness

- [ ] CHK001 Are the requirements for Stop, Pause and Resume stated for both factory windows? [Completeness, Spec §FR-001, §FR-005]
- [ ] CHK002 Is every moment named at which a request must be looked at before a paid send? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it stated what the end of each window does with a running batch? [Completeness, Spec §FR-006]
- [ ] CHK004 Is it stated that nothing is sent again and that plan, consent and records stay unchanged? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK005 Is "a song already started" defined so that a tester can count it? [Clarity, Spec §Assumptions]
- [ ] CHK006 Is it clear how long a request holds and what ends it? [Clarity, Spec §FR-011]
- [ ] CHK007 Is the content of the failure message (which mark, path, reason, what still holds) specified? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 Do FR-001 and FR-011 agree on a Stop that comes while no song runs? [Consistency, Spec §Edge Cases]
- [ ] CHK009 Is the order between Stop and Pause, and between mark and request, free of contradiction? [Consistency, Spec §FR-012]

## Acceptance Criteria Quality

- [ ] CHK010 Can SC-001 to SC-004 be counted without judgement? [Measurability, Spec §SC-001]
- [ ] CHK011 Does every functional requirement have an acceptance scenario or an edge case? [Traceability]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are a failed write, a failed removal and a presence that can't be examined each covered? [Coverage, Spec §FR-003, §FR-005, §FR-007]
- [ ] CHK013 Is the request that comes during the usage reading covered? [Coverage, Spec §User Story 1]
- [ ] CHK014 Is another chosen run folder during a run covered? [Coverage, Spec §FR-008]
- [ ] CHK015 Is the state after the studio ends without a written mark described? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK016 Is it documented that several songs may be in flight, against the assignment's "one song"? [Assumption, Spec §Assumptions]
- [ ] CHK017 Are the borders to MG-4850 and MG-4864 stated? [Dependency, Spec §Assumptions]
