# Review Checklist: Quiet-window readiness check (RP-206)

**Purpose**: Unit tests for the requirements text (outcome-blindness, readiness traceability, window ordering)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Are static per-driver requirements (sha, markers, position, wording) specified? [Completeness, Spec §FR-002]
- [x] CHK002 Is the marker set the lead must create defined? [Completeness, Spec §FR-004]
- [x] CHK003 Are window end and resume times required, so the build/gate count has a bounded interval? [Gap, Spec §FR-011] (fixed)
- [x] CHK004 Is the handling of drivers without any marker check specified? [Completeness, Spec §FR-003, US1 AS2]

## Requirement Clarity

- [x] CHK005 Is "paused line" defined per driver family, with what does not count? [Clarity, Spec §FR-005]
- [x] CHK006 Is "active lane/driver" (who needs a row) defined? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK007 Is the status of research's candidate driver list stated (until the lead confirms)? [Assumption, Spec §FR-002]

## Requirement Consistency

- [x] CHK008 Is the start-time rule (after the latest paused line) consistent across FR-007, SC-003 and US2 AS1? [Consistency]
- [x] CHK009 Is "nothing else on the machine" consistent with the window's own entry runner? [Conflict, Spec §Edge Cases] (fixed: window runner exempt)

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 countable from the record? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK011 Are ended lanes, in-flight rows and key-switch continuations addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are offline CPU drivers and helper scripts (watchdog, autocommit) covered? [Coverage, Spec §Edge Cases]

## Outcome-blindness and Safety

- [x] CHK013 Are forbidden reads and actions (run output, rulings file, holdout, markers, drivers, builds) named? [Coverage, Spec §FR-009]
- [x] CHK014 Is lead ownership of every change routed to a handoff note? [Completeness, Spec §FR-010]

## Notes

- 14/14 ticked after two spec fixes.
