# Apply Answer Checklist: Proposal screen shows why a candidate cannot be applied (MG-3012)

**Purpose**: Requirements quality for code parity with Apply, check order, nothing stored, the actor rule, reason text and the split
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-writing criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every refusal code Apply can return listed for the answer? [Completeness, Spec §FR-002]
- [x] CHK002 Is the answer for an applicable candidate specified (yes, no code, no reason)? [Completeness, Spec §US1, Data model]
- [x] CHK003 Is what "changes nothing" covers enumerated (version, reservation, approval, event)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is "plain reason" defined as non-empty words a person can read? [Clarity, Spec §FR-002]
- [x] CHK005 Is the order of checks stated as Apply's order? [Clarity, Spec §FR-006]
- [x] CHK006 Is it stated which single reason is given when several apply? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Do FR-004 (Apply unchanged) and the plan's shared check list agree? [Consistency, Plan §Summary]
- [x] CHK008 Are the code names identical in spec, data model and contract? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-004 countable (code named, 0 records added, same code, fault caught)? [Measurability]
- [x] CHK010 Is the planted fault named? [Measurability, Spec §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK011 Is the agent/system actor case specified with its code? [Coverage, Spec §US2]
- [x] CHK012 Are unknown id, held (being applied) and asking twice addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the "another window applied one" case covered by re-reading first? [Coverage, Spec §FR-006]
- [x] CHK014 Is pressing Apply after a "cannot apply" answer specified? [Coverage, Spec §US1 scenario 3]

## Dependencies and Assumptions

- [x] CHK015 Is the studio window wiring named as a split with its area? [Dependency, Spec §Assumptions]
- [x] CHK016 Are Qt-free, offline, no provider, no metric rows and no stored format change stated? [Constraint, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers and never changes them.
