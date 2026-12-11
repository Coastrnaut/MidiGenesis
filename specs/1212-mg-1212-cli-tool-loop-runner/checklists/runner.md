# Requirements Quality Checklist: CLI tool-loop runner (MG-1212)

**Purpose**: Unit tests for the requirements of stream mapping, loop budget, typed stops, isolation and the record
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Stream mapping

- [ ] CHK001 - Is every loop-result field mapped to a named source (stream event or host record)? [Completeness, Spec §FR-003, research R2]
- [ ] CHK002 - Is the turn-counting rule defined, including the reported `num_turns`? [Clarity, Clarifications]
- [ ] CHK003 - Are the parity fields listed, with the excluded ones (ids, usage) named and justified? [Clarity, Clarifications, Spec §SC-001]

## Loop budget

- [ ] CHK004 - Is `loop_turn_budget` defined once, with its clamp and its mapping on each backend? [Clarity, Spec §FR-004]
- [ ] CHK005 - Is the mismatch flag named and its comparability outcome stated? [Completeness, Spec §FR-004, US2]
- [ ] CHK006 - Is the source of the requirement cited (PM relay of research C1)? [Traceability, Spec §FR-004]

## Typed stops

- [ ] CHK007 - Does every stop (limit, swap, uncertain, error, timeout, start failure, host stop) have a code? [Completeness, Spec §FR-005..FR-008, Edge Cases]
- [ ] CHK008 - Is the no-restart rule stated with its single exception (the final turn)? [Consistency, Spec §FR-006, FR-007]
- [ ] CHK009 - Is the default wall-clock limit quantified? [Clarity, Clarifications]

## Isolation and credentials

- [ ] CHK010 - Are the forbidden flag (bare mode) and the allow-listed environment stated? [Completeness, Spec §FR-002, FR-010]
- [ ] CHK011 - Is the working folder requirement (new, empty, outside the repository) stated? [Clarity, Spec §FR-002]
- [ ] CHK012 - Is the boundary with MG-1215 for further isolation flags stated? [Scope, Spec Assumptions]

## Record and rulings

- [ ] CHK013 - Is the record's key set defined in a contract? [Completeness, Spec §FR-009, contracts/cli-loop-record.md]
- [ ] CHK014 - Are the owner's rulings Q2-Q8 cited with time and wording, each with what this feature does about it? [Traceability, Spec Assumptions]
- [ ] CHK015 - Is the interim invoker/parser divergence from MG-1206/1207 stated? [Dependency, Spec Assumptions, plan Complexity Tracking]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
