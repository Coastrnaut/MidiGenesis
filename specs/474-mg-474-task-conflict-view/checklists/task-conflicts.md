# Task Conflict Requirements Quality Checklist: MG-474

**Purpose**: Reviewer audit of the MG-474 requirements (scope overlaps, conflicting proposals, compare/rebase/reject, no forced merge, regression, lock and revision invariants, network, durability, human control, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked; `/speckit-implement` reads them but never changes the markers.

## Requirement Completeness

- [ ] CHK001 - Are the three conditions of a scope overlap (independence, shared bars, shared tracks) all stated? [Completeness, Spec §FR-001, §Clarifications]
- [ ] CHK002 - Are all kinds of proposal overlap enumerated (note id, cell, chord bar, whole track, whole song)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are recorded conflicts (MG-365) included with reasons? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are all three actions specified with their outcomes? [Completeness, Spec §FR-004..FR-006]

## Requirement Clarity

- [ ] CHK005 - Are "undecided" and "superseded" defined? [Clarity, Spec §Assumptions]
- [ ] CHK006 - Is the rebase target version (head of the session's branch) stated? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is the case where a candidate cannot be rejected (task not waiting) specified? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is "no forced merge" consistent with AutoCreator section 5 (no automatic merge of conflicting notes)? [Consistency, Spec §FR-007]
- [ ] CHK009 - Is reject consistent with person-only mode decisions (MG-367..369)? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK010 - Can "exactly compare, rebase and reject" be verified objectively? [Measurability, Spec §SC-003]
- [ ] CHK011 - Are the records each action may write enumerated? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are empty views, decided/superseded candidates and already-current rebases covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Are agent and system attempts to reject covered? [Coverage, Spec §US3]
- [ ] CHK014 - Is read-only behaviour for each action specified? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK015 - Are "viewing and compare store nothing", "no network" and "no Qt in core" stated? [Spec §NFR-001]
- [ ] CHK016 - Is the performance target quantified? [Clarity, Spec §NFR-002]
- [ ] CHK017 - Are keyboard access, spoken names and non-colour cues required for the actions? [Coverage, Spec §FR-009]

## Dependencies, Invariants and Evidence

- [ ] CHK018 - Is it stated that lock and stale checks of MG-365 and the mode decisions are preserved (no new write path)? [Dependency, Plan §Summary]
- [ ] CHK019 - Are prior regressions identified (conflict resolution, approval inbox, guided mode, candidate store)? [Dependency, Plan §Testing]
- [ ] CHK020 - Is the separation from version merge conflicts (MG-385) documented? [Dependency, Plan §Divergence note]
- [ ] CHK021 - Is the expected evidence identified (red phase, targeted runs, mock labelling)? [Traceability, Plan §Testing]

## Notes

- 21 items, all unchecked for the lead's review.
