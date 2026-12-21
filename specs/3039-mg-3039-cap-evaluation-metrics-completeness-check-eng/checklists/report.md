# Requirements Quality Checklist: Completeness check of a song against its plan (MG-3039)

**Purpose**: Unit tests for the requirements on the report on planned and rendered material
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done. Every item was
reviewed against spec, plan and contract on 2026-12-21, before the analysis.

## Requirement Completeness

- [x] CHK001 - Is it stated for which parts and sections a line is required, and that none may be missing? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all states and all gap reasons listed? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK003 - Is it stated where a musician finds the report and that it writes nothing? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK004 - Is "rendered output" defined by something that can be counted? [Clarity, Spec §FR-002, Assumptions]
- [x] CHK005 - Is the order of the reasons fixed when several apply? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK006 - Is the difference between a gap and a planned rest unambiguous? [Clarity, Spec §Edge Cases, Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK007 - Are a song without a plan and a plan kept for reference covered? [Coverage, Spec §Edge Cases, §FR-006, §FR-007]
- [x] CHK008 - Are renamed parts, parts outside the plan, repeated section names and held notes covered? [Edge Case, Spec §Edge Cases]

## Truthfulness

- [x] CHK009 - Is it stated what makes a report false and that such a report is never shown? [Completeness, Spec §FR-005]
- [x] CHK010 - Is the limit of the measure part of the report (no audio, no quality judgement)? [Honesty, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK011 - Is every criterion countable and tied to a named test? [Measurability, Spec §SC-001..SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
