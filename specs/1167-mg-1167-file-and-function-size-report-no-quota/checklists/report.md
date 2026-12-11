# Size Report Requirements Checklist: no quota

**Purpose**: Unit tests for the requirements of MG-1167 (scope, ranking, function rule, change section, no-quota wording, determinism, exclusions and pinned files)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Clarity

- [x] CHK001 - Does the Key Entity's "date" conflict with FR-009's byte-identical output? [Conflict, Spec §FR-009, Key Entities]
- [x] CHK002 - Is a CMake "function" (function/macro blocks) defined for the function list? [Gap, Spec §FR-001, §FR-012]
- [x] CHK003 - Is "pinned" defined by named sources (registration paths, frozen lists, schema files)? [Clarity, Spec §FR-007]
- [x] CHK004 - Is the forbidden wording of FR-005 given as a plain word list? [Clarity, Spec §FR-005]
- [x] CHK005 - Is "files that moved" in the change section defined with a rule that can be computed from the previous report? [Ambiguity, US2]

## Requirement Completeness

- [x] CHK006 - Is the program and command form (including the write command of FR-010) named? [Gap, Spec §FR-010]
- [x] CHK007 - Are exit codes stated (never failing for size; failing only when unwritable)? [Completeness, Spec §FR-004]
- [x] CHK008 - Is the source of the commit identifier in the report stated? [Gap, Key Entities]
- [x] CHK009 - Is the "tracked files only" scope (versus build outputs) stated? [Gap, Spec §FR-001]

## Requirement Consistency

- [x] CHK010 - Does FR-008's planted set include the 10,000-line function of SC-004? [Consistency, Spec §FR-008, §SC-004]
- [x] CHK011 - Is the "known limits" list of the scanner (Clarifications) consistent with the Edge Cases on lambdas and macros? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Is "fixture accuracy is exact" turned into expected report files that tests compare? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK013 - Is SC-003 tied to a fixed commit option so the comparison is meaningful? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is the unreadable-file case (listed, still passes) stated as a requirement? [Coverage, Edge Cases]
- [x] CHK015 - Is the tie-break order stated as a requirement? [Coverage, Edge Cases]
- [x] CHK016 - Is a malformed previous report handled (treated as first report with a note)? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK017 - Is a run-time bound stated? [Gap, Non-Functional]
- [x] CHK018 - Is the no-regex rule stated for the scanner? [Gap]

## Dependencies and Assumptions

- [x] CHK019 - Are MG-1006's exclusion rules and MG-1029/1030 as readers named with their effect? [Dependency, Assumptions]
