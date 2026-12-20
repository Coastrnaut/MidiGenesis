# Requirements Quality Checklist: energy section inspection (MG-1438)

**Purpose**: Unit tests for the requirements (measurement clarity, UI, test coverage)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are both denominators (bars in the mean, busiest-bar scale) named as required content? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 - Is the per-bar content (bar number, value or "no material") specified with its precision? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the panel's update trigger (selection change, song change) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is the raw energy formula stated in words so "raw value" is unambiguous? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK005 - Is the bar numbering convention (1-based) stated? [Clarity, Clarifications]
- [x] CHK006 - Is "denominator" in the ledger AC interpreted explicitly? [Clarity, Spec Assumptions]

## Requirement Consistency

- [x] CHK007 - Is the inspection's mean consistent with the existing section description (same bars left out)? [Consistency, Spec §FR-002, §FR-005]
- [x] CHK008 - Is the read-only rule consistent with the panel's existing target editor (inspection never edits)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK009 - Is the named test tied to a planted song with known expected values? [Measurability, Spec §FR-006, US1 scenario 1]
- [x] CHK010 - Do the success criteria state a precision (two decimals) for value comparison? [Measurability, Spec §SC-001]

## Scenario & Edge Case Coverage

- [x] CHK011 - Are a section with no material and a song with no material both covered? [Edge Case, Spec US1 scenarios 3-4]
- [x] CHK012 - Are overlapping sections and an out-of-range section index covered? [Edge Case, Spec Edge Cases]

## Non-Functional

- [x] CHK013 - Is accessibility of the new panel text (spoken/readable, not colour only) addressed? [Accessibility, plan Constitution Check]
- [x] CHK014 - Is it stated that no metric or CHART value changes? [Non-functional, Spec §FR-005, plan]

## Notes

- `/speckit-implement` reads checklist state and does not change markers.
