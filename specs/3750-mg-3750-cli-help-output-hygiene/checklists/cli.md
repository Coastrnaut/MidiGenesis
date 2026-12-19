# Help and Output Contract Checklist: MG-3750

**Purpose**: Unit tests for the requirements of the help, stderr and stdout contract
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the layout of a usage block (first line, body lines, last line) fully specified? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the stream and exit code given for each of: bare call, `--help`, `CMD --help`, wrong call? [Completeness, Spec §FR-002..FR-004, Clarifications]
- [x] CHK003 - Are the commands whose JSON is indented named? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 - Is "over the limit" quantified with a byte count and its exception? [Clarity, Spec §FR-006, Key Entities]
- [x] CHK005 - Is "continuation line" defined so the block is unambiguous for multi-line commands? [Clarity, Spec §FR-002]
- [x] CHK006 - Is "clean input" for the quiet-stderr rule tied to named planted inputs? [Clarity, Spec §FR-005, Assumptions]

## Requirement Consistency

- [x] CHK007 - Is the scope of `--help` (listed commands vs every command) stated the same in spec and plan? [Consistency, Spec §FR-001, Plan]
- [x] CHK008 - Does FR-007 (no `source` with `--out`) agree with FR-006's exception for the printed chart text? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK009 - Is `--help` given together with other options covered? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Are commands with sub-commands (`chart`, `occurrences`) covered by the block rule? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Are diagnostic warnings distinguished from noise for the quiet-stderr rule? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-001..SC-004 be checked from exit codes, stream contents and line lengths alone? [Measurability, Spec §SC-001..SC-004]

## Dependencies and Assumptions

- [x] CHK013 - Is the effect on existing JSON consumers (whole-document parsers) addressed? [Dependency, Spec §Edge Cases]
- [x] CHK014 - Are out-of-scope output problems listed so the boundary is clear? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
