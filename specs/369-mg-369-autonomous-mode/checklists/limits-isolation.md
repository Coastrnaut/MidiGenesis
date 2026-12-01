# Limits and Isolation Checklist: MG-369 Autonomous mode

**Purpose**: Unit tests for the requirements of autonomous mode: explicit start, bounded requests/time/cost, saved progress, locks, main isolation, explicit promotion.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all three limits defined with units and ranges? [Completeness, Spec Edge Cases]
- [x] CHK002 - Is what counts as one request defined (every journal attempt, whatever its outcome)? [Completeness, Clarifications]
- [x] CHK003 - Is "saved progress" enumerated (draft versions, checkpoints, candidates, decisions, counters)? [Completeness, Spec §FR-004]
- [x] CHK004 - Are both acceptance policies specified with their effect on results? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is unknown cost handling unambiguous (conservative reservation, never zero)? [Clarity, Clarifications]
- [x] CHK006 - Is the time base (first start, injected clock, persisted) stated? [Clarity, Spec Edge Cases]
- [x] CHK007 - Is the effect of a stop on the session status stated (no status change; starts refused)? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Are staging and promotion rules consistent with MG-368? [Consistency, Spec Assumptions]
- [x] CHK009 - Is the explicit start consistent with the MG-367 plan approval record? [Consistency, Spec Assumptions]
- [x] CHK010 - Is the admission check consistent with the MG-340 intent ordering (check before the intent)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Are limit outcomes stated as exact counts (N admitted, all later refused)? [Measurability, Spec §SC-001]
- [x] CHK012 - Is main isolation measurable across the whole session? [Measurability, Spec §SC-002]

## Scenario Coverage

- [x] CHK013 - Are restart scenarios covered for counters, clock and stops? [Recovery, Spec §SC-004]
- [x] CHK014 - Is raising limits after a stop covered? [Alternate Flow, Spec US2 scenario 3]
- [x] CHK015 - Is locked material covered for staging? [Coverage, Spec §FR-006]

## Non-Functional Requirements

- [x] CHK016 - Is it required that the controls never send requests themselves? [Security, Spec §FR-008]
- [x] CHK017 - Is store parity required? [Durability, Spec §FR-008]

## Dependencies & Assumptions

- [x] CHK018 - Is the boundary with the provider layer (dispatcher calls admission) documented? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; person-only approvals bound to plan digests, protected main, bounded autonomous runs, safe pause and stop_token cancellation cross-checked against tests.
