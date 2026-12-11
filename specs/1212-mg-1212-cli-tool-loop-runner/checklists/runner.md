# Requirements Quality Checklist: CLI tool-loop runner (MG-1212)

**Purpose**: Unit tests for the requirements of stream mapping, loop budget, typed stops, isolation and the record
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Stream mapping

- [x] CHK001 - Is every loop-result field mapped to a named source (stream event or host record)? [Completeness, Spec §FR-003, research R2]
- [x] CHK002 - Is the turn-counting rule defined, including the reported `num_turns`? [Clarity, Clarifications]
- [x] CHK003 - Are the parity fields listed, with the excluded ones (ids, usage) named and justified? [Clarity, Clarifications, Spec §SC-001]

## Loop budget

- [x] CHK004 - Is `loop_turn_budget` defined once, with its clamp and its mapping on each backend? [Clarity, Spec §FR-004]
- [x] CHK005 - Is the mismatch flag named and its comparability outcome stated? [Completeness, Spec §FR-004, US2]
- [x] CHK006 - Is the source of the requirement cited (PM relay of research C1)? [Traceability, Spec §FR-004]

## Typed stops

- [x] CHK007 - Does every stop (limit, swap, uncertain, error, timeout, start failure, host stop) have a code? [Completeness, Spec §FR-005..FR-008, Edge Cases]
- [x] CHK008 - Is the no-restart rule stated with its single exception (the final turn)? [Consistency, Spec §FR-006, FR-007]
- [x] CHK009 - Is the default wall-clock limit quantified? [Clarity, Clarifications]

## Isolation and credentials

- [x] CHK010 - Are the forbidden flag (bare mode) and the allow-listed environment stated? [Completeness, Spec §FR-002, FR-010]
- [x] CHK011 - Is the working folder requirement (new, empty, outside the repository) stated? [Clarity, Spec §FR-002]
- [x] CHK012 - Is the boundary with MG-1215 for further isolation flags stated? [Scope, Spec Assumptions]

## Record and rulings

- [x] CHK013 - Is the record's key set defined in a contract? [Completeness, Spec §FR-009, contracts/cli-loop-record.md]
- [x] CHK014 - Are the owner's rulings Q2-Q8 cited with time and wording, each with what this feature does about it? [Traceability, Spec Assumptions]
- [x] CHK015 - Is the interim invoker/parser divergence from MG-1206/1207 stated? [Dependency, Spec Assumptions, plan Complexity Tracking]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
