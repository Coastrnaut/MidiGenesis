# Requirements Quality Checklist: style profile (MG-1440)

**Purpose**: Unit tests for the requirements (declaration gate, statistics only, provenance hashes, generate defaults)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is it specified that the declaration is checked before any file is read and that nothing is written without it? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the exact declaration text specified? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 - Is every statistic defined with its aggregate, rounding and tie rule? [Completeness, Spec §FR-003, data-model.md]
- [x] CHK004 - Are all exit codes listed? [Completeness, contracts/style-profile.md]

## Requirement Clarity

- [x] CHK005 - Is "trains no model" made checkable (the profile holds only the listed statistics plus method text)? [Clarity, Spec §FR-004, §SC-003]
- [x] CHK006 - Is the median for an even count defined? [Clarity, data-model.md]
- [x] CHK007 - Is it stated which defaults `generate` applies now and which are only recorded? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 - Do spec scenarios, success criteria and quickstart name the same planted keys and tempos? [Consistency, Spec §US1, §SC-001, quickstart.md]
- [x] CHK009 - Is precedence between explicit options and profile defaults consistent between spec and contract? [Consistency, Spec §US1-3, contracts]

## Scenario & Edge Case Coverage

- [x] CHK010 - Are empty folder, too many files, unreadable/invalid files, files without pitched notes and drum tracks covered? [Edge Case, Spec Edge Cases]
- [x] CHK011 - Is a malformed or declaration-less profile given to `generate` covered? [Exception Flow, Spec Edge Cases]

## Non-Functional & Assumptions

- [x] CHK012 - Is the privacy rule (file names only, no folder path) stated? [Privacy, Clarifications]
- [x] CHK013 - Is offline, read-only-except-output behaviour stated? [Non-functional, Spec §FR-006]
- [x] CHK014 - Is the idea-source HOLD recorded as an assumption reported to the lead? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state and does not change markers.
