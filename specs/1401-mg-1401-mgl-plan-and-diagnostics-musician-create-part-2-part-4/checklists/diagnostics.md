# Diagnostics Requirements Checklist: No silent recorded-only MGL constructs (MG-1401)

**Purpose**: Unit tests for the requirements of MG-1401 (diagnostics, compatibility, test coverage)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every construct that the starting point reports with `mgl.compile.unrealized` given a disposition (warning, realised, or kept as a note with a reason)? [Completeness, Spec §Starting point, FR-001..FR-004]
- [x] CHK002 Are the severity, code, path and content of each new report specified? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK003 Are the surfaces that must show the reports (compile, validate, studio editor, MCP validate, lint) named? [Completeness, contracts/no-effect-constructs.md]
- [x] CHK004 Are the registry, coverage, grammar export and versioning updates required? [Completeness, Spec §FR-005, FR-007]

## Requirement Clarity

- [x] CHK005 Is "the harmony every section the track plays uses" defined, including the default name `main` and sections with no harmony? [Clarity, Spec §FR-002, research R3]
- [x] CHK006 Is the condition for an ENGINE track's FOLLOW HARMONY that is not realised stated without ambiguity (other harmony, mode, theme cells)? [Clarity, Spec §FR-001, research R3]

## Requirement Consistency

- [x] CHK007 Is the choice of warning over error consistent with the AC's wording, with the reason and the later owner option recorded? [Consistency, Spec §Clarifications, Assumptions, research R1]
- [x] CHK008 Is the GENRE exception consistent between Clarifications, Edge Cases and FR-004? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Can "notes byte-identical" be measured objectively (planted comparisons and the version corpus)? [Measurability, Spec §SC-003, FR-006]
- [x] CHK010 Does the planted test cover every construct row of the data model? [Coverage, Spec §FR-008]

## Edge Case Coverage

- [x] CHK011 Are tracks with no material, IN-block occurrences and repeated occurrences addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the effect on saved songs and exit codes stated? [Edge Case, Spec §Clarifications, contract]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
