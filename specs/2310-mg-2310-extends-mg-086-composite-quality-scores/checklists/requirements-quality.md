# Requirements Quality Checklist: MG-2310 genre profile mismatch warning

**Purpose**: Review the wording, scope and invariants of the MG-2310 requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the exact warning text, including quoting of the profile name, specified? [Completeness, Spec §FR-001]
- [x] CHK002 Is the count line's wording and the condition for printing it specified? [Completeness, Spec §FR-002]
- [x] CHK003 Is it stated which candidates get no warning (no GENRE recorded, matching GENRE)? [Coverage, Spec §Edge Cases]
- [x] CHK004 Is the source of a song's GENRE named? [Dependency, Spec §Assumptions]

## Requirement Clarity

- [x] CHK005 Is the normalisation of both names (case, spaces, hyphens, "range-" prefix, "-v<digits>" suffix) defined without ambiguity? [Clarity, Spec §FR-003]
- [x] CHK006 Is the placement of the warnings relative to existing summary lines specified? [Clarity, Spec §FR-005]
- [x] CHK007 Is the order of warning lines (candidate order) specified? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK008 Do FR-004 (no field added) and the plan's choice of the summary array agree? [Consistency, Spec §FR-004]
- [x] CHK009 Is the --previous-profile case consistent between the clarifications and FR-005? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 Is byte identity of reports without --weight-profile stated as a measurable outcome? [Measurability, Spec §FR-004, §US1 scenario 4]
- [x] CHK011 Is the planted fault (warning removed) named with its expected failing test? [Measurability, Spec §SC-003]
- [x] CHK012 Are "no schema, reference or golden change" outcomes countable? [Measurability, Spec §SC-002]

## Non-Functional and Scope

- [x] CHK013 Is it stated that no metric, ranking or objective value changes (decision 325)? [Scope, Spec §FR-004]
- [x] CHK014 Is it stated that the warning is advice and never changes the exit status? [Clarity, Spec §FR-005]
- [x] CHK015 Is the wording free of quality claims about the songs? [Clarity, Spec §FR-001]

## Notes

- `/speckit-implement` reads these markers and does not change them.
