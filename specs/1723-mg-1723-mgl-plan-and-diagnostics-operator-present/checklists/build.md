# Build Checklist: MGL lint shows each problem once; decompile writes whole tempos

**Purpose**: Requirements-quality review of the CLI output contract, the tempo rounding and the lint note naming
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the exact text and position of the single summary line specified? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the pairs of validation and lint codes that count as one problem listed exhaustively? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the rule for exact duplicates (which fields must match) stated? [Completeness, Spec §FR-001]
- [x] CHK004 - Are the lines that are not counted (flag, skipped) named? [Completeness, Clarifications]
- [x] CHK005 - Is the behaviour when no decimal with at most 3 places maps to the same microseconds stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK006 - Is "shortest decimal" defined (fewest places from 0 to 3, first match)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "written as a note name" distinguished from interval and transformed motifs? [Clarity, Spec §FR-005, Edge Cases]
- [x] CHK008 - Is it clear which output stream each kind of line uses? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Do the acceptance scenario counts (warnings=2 for grammar_2) agree with the pairing rule? [Consistency, Spec §US1]
- [x] CHK010 - Are the exit-code rule (unchanged) and the parse-failure clarification consistent? [Consistency, Spec §FR-003]
- [x] CHK011 - Are the JSON outputs consistently excluded in spec, plan and contract? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [x] CHK012 - Do SC-001 and SC-002 name the CTest ids of the ledger acceptance? [Measurability, Spec §SC]
- [x] CHK013 - Is the flat-spelling criterion objectively checkable (contains Bb4, not A#4)? [Measurability, Spec §SC-003]

## Scenario and Edge Coverage

- [x] CHK014 - Is the failing-validation scenario with --lint covered? [Coverage, Spec §US1-3]
- [x] CHK015 - Is the no-lint path required to stay unchanged? [Coverage, Spec §US1-4]
- [x] CHK016 - Is round-trip exactness of decompile required? [Coverage, Spec §SC-004]

## Dependencies and Assumptions

- [x] CHK017 - Is the MGL versioning record and version-corpus note named as required output? [Dependency, Spec §FR-006]
- [x] CHK018 - Is the out-of-scope decompile pitch spelling recorded as an assumption? [Assumption]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
