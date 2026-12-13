# Isolation Requirements Checklist: Plan cell edit isolation

**Purpose**: Unit tests for the requirements on cell coordinates and the outside comparison
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.
Evaluated by the build agent against spec, plan and contract, as the repository rules ask.

- [x] CHK001 - Is the bar numbering of a file with a pickup stated for both the plan and the file? [Clarity, Spec §FR-001]
- [x] CHK002 - Is it stated which events belong to the cell and which stay outside? [Completeness, Spec §FR-004]
- [x] CHK003 - Is a note that crosses a cell edge assigned to one side? [Edge Case, Spec §Edge Cases]
- [x] CHK004 - Is "byte-identical" defined for the edited track, where MIDI stores time differences? [Clarity, Spec §Clarifications]
- [x] CHK005 - Does every refusal have a named code? [Completeness, Spec §FR-007]
- [x] CHK006 - Are the two checks (outside identical, changed notes) kept apart in the requirements? [Consistency, Spec §FR-006]
- [x] CHK007 - Is each planted change listed so that a missed one can be counted? [Measurability, Spec §SC-002]
- [x] CHK008 - Are unpaired note events addressed? [Gap, Contract]
- [x] CHK009 - Is the boundary to MG-3437 stated? [Scope, Spec §Assumptions]
