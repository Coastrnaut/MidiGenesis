# Take History Checklist: MG-3031

**Purpose**: Requirements-quality review of the factory take history
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Is the one-of rule (a take link or a reason, never both, never neither) stated for every attempt? [Completeness, Spec §FR-002]
- [x] CHK002 - Is every no-output reason code listed by name? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the content of a take link (relative path and fingerprint) specified? [Completeness, Spec §FR-002, §Key Entities]
- [x] CHK004 - Is the order of entries specified? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK005 - Is "clean" defined, including which reasons keep a history clean? [Clarity, Spec §Clarifications, §FR-006]
- [x] CHK006 - Is the detail carried by "not built" specified (which codes, from where)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the condition for giving a link (file present and fingerprint equal to the record) unambiguous? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 - Is the held-but-built case consistent between Edge Cases, Clarifications and FR-002 (link plus held reasons)? [Consistency]
- [x] CHK009 - Do the exit codes in FR-006 match the "clean" definition? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 - Is the planted fault named for the test? [Measurability, Spec §FR-007]
- [x] CHK011 - Is the test folder's composition (5 attempts of named kinds) stated so the outcome is countable? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are an empty folder, a non-folder path, stray folder names and an unreadable record addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are damaged takes (missing file, changed bytes) covered as exception flows? [Exception Flow, Spec §US2]

## Non-Functional and Constraints

- [x] CHK014 - Is the read-only requirement measurable (files byte-identical after reading)? [Non-Functional, Spec §FR-005, §SC-003]
- [x] CHK015 - Is the scope limit (attempt folders only, event log left to `factory state`) stated to the reader of the output? [Scope, Spec §FR-008]

## Dependencies, Assumptions and Split

- [x] CHK016 - Is the dependency on the folder layout written by `factory post` recorded? [Assumption, Spec §Assumptions]
- [x] CHK017 - Are runner-side dispatch refusals and cutoff/timeout classification recorded as a split rather than left unstated? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
