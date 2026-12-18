# Quiet Refusal Checklist: The quiet marker stops gates, builds and tests

**Purpose**: Requirements quality for the gate's quiet refusal
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is every gate action (run, prepare, step, commands) assigned refused or not refused? [Completeness, Spec §FR-001, §FR-003, §Clarifications]
- [x] CHK002 Is the content of the refusal message specified (path and first line)? [Completeness, Spec §FR-001]
- [x] CHK003 Is "nothing written" spelled out (gate lock, run folder, gate.owner, steps)? [Completeness, Spec §FR-002]
- [x] CHK004 Is the source of the token folder defined, including the switched-off case? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is "refuse" distinguished from "wait" for the gate? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "a run that has already started" defined for the gate? [Clarity, Spec §Assumptions, US3]

## Requirement Consistency

- [x] CHK007 Is the wrapper's existing behaviour described consistently with AC-1 (refuses every pool, names path and first line)? [Consistency, Spec §Background, §FR-005]
- [x] CHK008 Does every FR have a test case in the plan, including the not-refused actions (step, commands) and the switched-off folder? [Consistency, Plan §Design]

## Edge Case Coverage

- [x] CHK009 Are the empty marker, a marker deleted mid-check and a resumed run covered? [Edge Case, Spec §Edge Cases]

## Dependencies and Isolation

- [x] CHK010 Is the test required to use a private token folder and repository, never the shared ones? [Spec §FR-006]
- [x] CHK011 Are the success criteria countable (0 run folders, 100% refusals, pass unchanged)? [Measurability, Spec §SC-001..SC-004]

## Notes

- `/speckit-implement` reads checklist state and does not change the markers.
