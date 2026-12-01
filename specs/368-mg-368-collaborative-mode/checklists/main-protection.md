# Main Protection and Milestones Checklist: MG-368 Collaborative mode

**Purpose**: Unit tests for the requirements of collaborative mode: main protection, milestones, safe auto-staging, explicit merge.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all writers of main during a collaborative session enumerated (only the person's merge)? [Completeness, Spec §FR-006]
- [x] CHK002 - Are the validity rules of a milestone definition (coverage, uniqueness, names, count) specified? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK003 - Is every condition of "safe" auto-staging listed? [Completeness, Spec §FR-004, Clarifications]
- [x] CHK004 - Are the records for staging, holds, milestone decisions and merges specified with their fields? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "milestone approved" defined in terms of the newest decision? [Clarity, Spec §FR-003]
- [x] CHK006 - Is the order dependency between milestones unambiguous (all earlier milestones approved)? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "final" for milestone tasks defined (succeeded or cancelled)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 - Is the plan approval rule consistent with MG-367 (digest-bound, person only)? [Consistency, Clarifications]
- [x] CHK009 - Are held-candidate decisions consistent with MG-367 patch decisions (compare-and-commit against the candidate base)? [Consistency, Spec §FR-005]
- [x] CHK010 - Is the paused-session behaviour consistent with MG-359 (no system moves while paused)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Is "main unchanged until the approved merge" measurable at every step? [Measurability, Spec §SC-001]
- [x] CHK012 - Is "staged exactly once" measurable, including the repeat after a stop? [Measurability, Spec §SC-002, Edge Cases]

## Scenario Coverage

- [x] CHK013 - Is a merge against an outdated main covered? [Exception Flow, Spec US3]
- [x] CHK014 - Are rejected and revise milestone decisions covered (what remains locked)? [Coverage, Clarifications]
- [x] CHK015 - Is redefinition of milestones after work started covered? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK016 - Is the absence of provider/network work required for the collaborative controls? [Security, Spec §FR-008]
- [x] CHK017 - Is store parity (memory vs SQLite) required? [Durability, Spec §FR-008]

## Dependencies & Assumptions

- [x] CHK018 - Is reliance on the workspace's existing refusal of agent writes to main stated? [Assumption, Spec Assumptions]
- [x] CHK019 - Is the deferral of automatic rebase to MG-365 stated? [Dependency, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; person-only approvals bound to plan digests, protected main, bounded autonomous runs, safe pause and stop_token cancellation cross-checked against tests.
