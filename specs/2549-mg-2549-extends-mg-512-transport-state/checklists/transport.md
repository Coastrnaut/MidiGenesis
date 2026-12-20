# Transport Cut Point Requirements Quality Checklist: MG-2549

**Purpose**: Unit tests for the requirements of the release-tail cut point (completeness, clarity, consistency with MG-512, edge cases, measurability)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md), [contract](../contracts/transport-cut-point.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the cut point defined as a concrete, observable value (where it is read and when)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are both log entries for the previous owner (stopped, preempted) required to carry the cut point? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the content end defined, including what counts as audible (muted, soloed tracks)? [Completeness, Spec §FR-003, Plan research]
- [ ] CHK004 - Is the new owner's starting state (owner, position, loaded audio) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is the release-tail boundary unambiguous (strictly after the content end)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "documented point" tied to a named document and section? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is the cut behaviour (hard cut vs fade) decided? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is the MG-512 rule "nothing of the previous owner keeps sounding" consistent with the new requirements? [Consistency, Spec §FR-006]
- [ ] CHK009 - Are the note audition and candidate audition held to the same rule? [Consistency, Spec §Edge Cases, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK010 - Is the tolerance of SC-001 (one audio frame) stated so the comparison is objective? [Measurability, Spec §SC-001]
- [ ] CHK011 - Does SC-003 name what the planted revert restores (the stale value) so a fail is distinguishable? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are switches before the tail, inside the tail and while paused in the tail all covered? [Coverage, Spec §US1, §Edge Cases]
- [ ] CHK013 - Is the case of material with no tail addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is a reclaim of the same material (no reload, no log) kept from MG-512? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK015 - Are device-free testing and the owner-pending status of real listening stated? [Assumption, Spec §Assumptions]
- [ ] CHK016 - Is it stated that the state stays session-only and the core stays GUI-free? [Constraint, Spec §FR-006]

## Notes

- Reviewed by the feature agent before /speckit-analyze.
