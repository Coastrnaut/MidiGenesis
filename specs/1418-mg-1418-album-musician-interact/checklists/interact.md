# Requirements Quality Checklist: transitions switch and intended seam mark

**Purpose**: Unit tests for the requirements of MG-1418 (switch scope, byte identity, plan field, lane requests)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that code is done. Evaluated by the
feature author on 2026-12-12 (autonomous run); each note says why.

## Requirement Completeness

- [ ] CHK001 - Is "transition material" defined as the exact set of notes the switch removes? [Completeness, Spec §Assumptions, FR-002]
- [ ] CHK002 - Is the default state of the switch, and what it keeps unchanged, stated? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the report and diagnosis requirements for joins left out specified? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are the read, write and refusal rules of the plan field all stated? [Completeness, Spec §FR-004, FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "differs only in the transition notes" made measurable (windows, tracks, chords)? [Clarity, Spec §US1/AC2, SC-002]
- [ ] CHK006 - Is the transition window defined (which beats, which joins)? [Clarity, Spec §US1/AC2]
- [ ] CHK007 - Is it clear that the mark is a statement of the plan and not a quality verdict? [Clarity, Spec §FR-006, US2]

## Requirement Consistency

- [ ] CHK008 - Is the "off equals all-none" requirement consistent with keeping the report lines that differ? [Consistency, Spec §FR-002, FR-003]
- [ ] CHK009 - Are AC-1's byte-identity rules (MG-756 seam values, seam table) consistent with a new plan field? [Consistency, Spec §FR-004, FR-006]

## Acceptance Criteria Quality

- [ ] CHK010 - Does each acceptance scenario name a fixture and an observable result? [Measurability, Spec §US1, US2]
- [ ] CHK011 - Is a planted failure defined for AC-2, matching its fail text? [Measurability, Spec §US1/AC3]
- [ ] CHK012 - Can SC-004's "same bytes as before" be checked without the old build? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are a plan without transitions and an already-skipped fill covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is a non-boolean mark covered? [Exception Flow, Spec §US2/AC3]
- [ ] CHK015 - Is the source pickup (MG-1067 `pickupTicks`) excluded from "transition material"? [Edge Case, Spec §Clarifications]

## Dependencies and Lane Boundaries

- [ ] CHK016 - Are the out-of-lane parts (report label, user profile, CLI test, audit rows) each named with their owner? [Dependency, Spec §Dependencies, Plan §Requests]
- [ ] CHK017 - Is the AC-3 test name kept as the ledger states it? [Traceability, Spec §Input]
- [ ] CHK018 - Are the "written, not run" status and the deviation from test-first recorded? [Assumption, Spec §Assumptions, Plan §Constitution]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
