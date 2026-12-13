# Requirements Quality Checklist: transitions switch and intended seam mark

**Purpose**: Unit tests for the requirements of MG-1418 (switch scope, byte identity, plan field, lane requests)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that code is done. Evaluated by the
feature author on 2026-12-12 (autonomous run); each note says why.

## Requirement Completeness

- [x] CHK001 - Is "transition material" defined as the exact set of notes the switch removes? [Completeness, Spec §Assumptions, FR-002]
- [x] CHK002 - Is the default state of the switch, and what it keeps unchanged, stated? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the report and diagnosis requirements for joins left out specified? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the read, write and refusal rules of the plan field all stated? [Completeness, Spec §FR-004, FR-005]

## Requirement Clarity

- [x] CHK005 - Is "differs only in the transition notes" made measurable (windows, tracks, chords)? [Clarity, Spec §US1/AC2, SC-002]
- [x] CHK006 - Is the transition window defined (which beats, which joins)? [Clarity, Spec §US1/AC2]
- [x] CHK007 - Is it clear that the mark is a statement of the plan and not a quality verdict? [Clarity, Spec §FR-006, US2]

## Requirement Consistency

- [x] CHK008 - Is the "off equals all-none" requirement consistent with keeping the report lines that differ? [Consistency, Spec §FR-002, FR-003]
- [x] CHK009 - Are AC-1's byte-identity rules (MG-756 seam values, seam table) consistent with a new plan field? [Consistency, Spec §FR-004, FR-006]

## Acceptance Criteria Quality

- [x] CHK010 - Does each acceptance scenario name a fixture and an observable result? [Measurability, Spec §US1, US2]
- [x] CHK011 - Is a planted failure defined for AC-2, matching its fail text? [Measurability, Spec §US1/AC3]
- [x] CHK012 - Can SC-004's "same bytes as before" be checked without the old build? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are a plan without transitions and an already-skipped fill covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is a non-boolean mark covered? [Exception Flow, Spec §US2/AC3]
- [x] CHK015 - Is the source pickup (MG-1067 `pickupTicks`) excluded from "transition material"? [Edge Case, Spec §Clarifications]

## Dependencies and Lane Boundaries

- [x] CHK016 - Are the out-of-lane parts (report label, user profile, CLI test, audit rows) each named with their owner? [Dependency, Spec §Dependencies, Plan §Requests]
- [x] CHK017 - Is the AC-3 test name kept as the ledger states it? [Traceability, Spec §Input]
- [x] CHK018 - Are the "written, not run" status and the deviation from test-first recorded? [Assumption, Spec §Assumptions, Plan §Constitution]

## Notes

- CHK008 fixed: FR-002 now says the song equals the all-"none" song and only the report differs (FR-003 lines).
- CHK012 fixed: SC-004 now names the keys written and a parse-write fixed point instead of "the bytes before".
- All other items met as written: CHK001/015 (Assumptions, Clarifications), CHK005/006 (US1/AC2: last 4 beats before
  each planned join, tracks and chords), CHK016 (Plan §Requests names analysis, CLI and lead).

- `/speckit-implement` reads checklist state; it does not modify markers.
