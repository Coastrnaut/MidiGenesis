# Task Conflict Requirements Quality Checklist: MG-474

**Purpose**: Reviewer audit of the MG-474 requirements (scope overlaps, conflicting proposals, compare/rebase/reject, no forced merge, regression, lock and revision invariants, network, durability, human control, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked; `/speckit-implement` reads them but never changes the markers.

## Requirement Completeness

- [x] CHK001 - Are the three conditions of a scope overlap (independence, shared bars, shared tracks) all stated? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 - Are all kinds of proposal overlap enumerated (note id, cell, chord bar, whole track, whole song)? [Completeness, Spec §FR-002]
- [x] CHK003 - Are recorded conflicts (MG-365) included with reasons? [Completeness, Spec §FR-003]
- [x] CHK004 - Are all three actions specified with their outcomes? [Completeness, Spec §FR-004..FR-006]

## Requirement Clarity

- [x] CHK005 - Are "undecided" and "superseded" defined? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is the rebase target version (head of the session's branch) stated? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the case where a candidate cannot be rejected (task not waiting) specified? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is "no forced merge" consistent with AutoCreator section 5 (no automatic merge of conflicting notes)? [Consistency, Spec §FR-007]
- [x] CHK009 - Is reject consistent with person-only mode decisions (MG-367..369)? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 - Can "exactly compare, rebase and reject" be verified objectively? [Measurability, Spec §SC-003]
- [x] CHK011 - Are the records each action may write enumerated? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are empty views, decided/superseded candidates and already-current rebases covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Are agent and system attempts to reject covered? [Coverage, Spec §US3]
- [x] CHK014 - Is read-only behaviour for each action specified? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Are "viewing and compare store nothing", "no network" and "no Qt in core" stated? [Spec §NFR-001]
- [x] CHK016 - Is the performance target quantified? [Clarity, Spec §NFR-002]
- [x] CHK017 - Are keyboard access, spoken names and non-colour cues required for the actions? [Coverage, Spec §FR-009]

## Dependencies, Invariants and Evidence

- [x] CHK018 - Is it stated that lock and stale checks of MG-365 and the mode decisions are preserved (no new write path)? [Dependency, Plan §Summary]
- [x] CHK019 - Are prior regressions identified (conflict resolution, approval inbox, guided mode, candidate store)? [Dependency, Plan §Testing]
- [x] CHK020 - Is the separation from version merge conflicts (MG-385) documented? [Dependency, Plan §Divergence note]
- [x] CHK021 - Is the expected evidence identified (red phase, targeted runs, mock labelling)? [Traceability, Plan §Testing]

## Notes

- 21 items, all unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; in-memory reopen only (SQLite reopen not exercised); session runner does not yet record critic reports automatically; MG-476 CHK017 closed by FR-007
