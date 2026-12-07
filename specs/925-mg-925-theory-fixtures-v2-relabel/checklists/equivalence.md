# Equivalence and CLI Contract Checklist: theory fixtures version 2 relabelling (MG-925)

**Purpose**: Unit tests for the requirements of the version 2 port (byte identity, inputs, determinism, exit codes,
independence) before analyze and implement
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the byte-identity reference named exactly (tests/r6/theory/fixtures-v2, 316 dev files plus the manifest)? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all parts of build_v2 that decide bytes enumerated (relabel selection, C1-C4, C3 correction, A1, A2, new passages, manifest)? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the inputs and their fixed repository-relative paths specified? [Completeness, Spec §FR-004]
- [x] CHK004 - Is every result field specified? [Completeness, Spec §FR-006]
- [x] CHK005 - Are exit and error codes given for every failure (bad version, test split, --definitions, missing or unparsable input, output refusals)? [Completeness, Spec §FR-007, §FR-009]
- [x] CHK006 - Is the evidence log named? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 - Is "byte-identical" defined without tolerance? [Clarity, Spec §SC-001]
- [x] CHK008 - Is the set hash form stated (dev files only, as the manifest)? [Clarity, Spec §FR-006]
- [x] CHK009 - Is the output folder layout unambiguous (DIR/fixtures-v2/dev, manifest.json)? [Clarity, Spec §FR-001, §Clarifications]

## Requirement Consistency

- [x] CHK010 - Do the file counts agree across story, FR and success criteria (316 + manifest = 317)? [Consistency]
- [x] CHK011 - Do the exit codes in the stories, FR-007 and the contract agree? [Consistency, Spec §US1, §FR-007]
- [x] CHK012 - Is `--version 1` behaviour stated as unchanged from MG-924? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [x] CHK013 - Is every success criterion a mechanical comparison or a named CTest? [Measurability, Spec §SC-001..005]
- [x] CHK014 - Does the acceptance include a planted change so the comparison is live? [Acceptance Criteria, Spec §US1, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is the dry-run and overwrite behaviour specified (by reference to MG-924)? [Coverage, Spec §FR-007, §Clarifications]
- [x] CHK016 - Is list order versus key order addressed (sorted keys, list order as validity.py builds it)? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is repeatability specified? [Coverage, Spec §SC-004]

## Non-Functional, Independence and Inputs

- [x] CHK018 - Is independence from the product checkers stated with its enforcing test? [Completeness, Spec §FR-005, §FR-011]
- [x] CHK019 - Is the absence of clock, host and absolute path stated? [Completeness, Spec §FR-006, §SC-004]
- [x] CHK020 - Are test inputs restricted to committed fixtures and planted copies, excluding registered inputs and the holdout? [Coverage, Spec §FR-008]
- [x] CHK021 - Is a performance target given? [Non-Functional, Spec §SC-005]

## Dependencies and Assumptions

- [x] CHK022 - Is the dependency on MG-924 (shared module) and on the frozen v1 constants documented? [Dependency, Spec §Assumptions]
- [x] CHK023 - Is the fallback when G5b's governance test is absent documented? [Dependency, Spec §FR-011]

## Notes

- Evaluated by the group agent right after generation; spec fixes made in the same step (FR-007 parse errors, FR-008
  holdout exclusion, FR-010 evidence log, FR-011 governance fallback, SC-004 no path, SC-005 performance).
