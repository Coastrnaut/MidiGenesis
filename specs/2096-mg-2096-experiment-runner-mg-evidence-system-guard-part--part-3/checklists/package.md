# Requirements review checklist: test-only library rule, patterns and planted cases (MG-2096)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-19

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement completeness and clarity

- [x] CHK001 - Is every test-only name pattern listed, with case-insensitive matching stated? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK002 - Is the exact problem line and the exit code specified? [Clarity, Spec §FR-001]
- [x] CHK003 - Are both package forms (folder and ZIP) covered by the rule? [Coverage, Spec §FR-002]
- [x] CHK004 - Is the pattern written without requiring regex knowledge (prefix and suffix in plain words)? [Clarity, research.md]

## Consistency

- [x] CHK005 - Do the patterns agree between the spec clarifications, research and the contract? [Consistency, contracts/check.md]
- [x] CHK006 - Do the planted cases in the spec agree with the data model's case table (three failing, two passing)? [Consistency, Spec §FR-003, §SC-001..002]

## Edge cases and acceptance

- [x] CHK007 - Are look-alike names, nested plugin folders and several libraries at once addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK008 - Are the success criteria countable (3 of 3 failing, 2 of 2 passing)? [Measurability, Spec §SC-001..002]
- [x] CHK009 - Is it stated that existing rules and the package report stay unchanged for clean packages? [Scope, Spec §FR-004]
- [x] CHK010 - Is it stated that only planted packages are used in tests? [Assumption, Spec §Clarifications]

## Notes

- Reviewed 2026-12-19 against spec, plan, research, data model and contract; no spec change needed.
- `/speckit-implement` reads this state; it does not change the markers.
