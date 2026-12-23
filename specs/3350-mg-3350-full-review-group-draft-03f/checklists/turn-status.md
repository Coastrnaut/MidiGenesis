# Turn Status Checklist: MG-3350

**Purpose**: Requirements quality for the per-turn edit status
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is every requestable property (pitch, tempo, dynamics, structure, timing) defined with its parameters? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the measurement of each property stated (mean pitch, mean velocity, tempo at a bar, bar count)? [Completeness, Clarifications, Edge Cases]
- [x] CHK003 - Is the evidence content (values before and after, or the reason) required for every status? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "notes changed" defined by note tuples and the changed region by bars? [Clarity, Clarifications]
- [x] CHK005 - Are the tempo tolerance and bar numbering stated? [Clarity, Edge Cases, Assumptions]

## Consistency

- [x] CHK006 - Is it stated without exception that note change never decides the status? [Consistency, Spec §FR-004]
- [x] CHK007 - Is the loop order (turn n against the song before it) stated? [Consistency, Spec §FR-005, US4]

## Scenario and Edge Coverage

- [x] CHK008 - Are the unknown cases (timing, missing part, no notes in the bars) each given a reason? [Edge Case, Spec §FR-006, Edge Cases]
- [x] CHK009 - Are the three draft failing fixtures each a scenario, including the no-note-change case with region none? [Coverage, Spec US1-US3, SC-002]

## Notes

- `/speckit-implement` reads this state; it does not change markers.
