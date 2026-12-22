# Import Limits Checklist: Importing a very large project is refused cleanly

**Purpose**: Requirements-quality review of MG-2445 (limits, early refusal, no side effects, unchanged fitting imports)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 - Are both limits named with their values in the person's sentence? [Completeness, Spec §FR-001, FR-002, Key Entities]
- [x] CHK002 - Is the point of refusal (before the target folder is created) stated for both cases? [Completeness, Spec §FR-002, US1/AC1-2]
- [x] CHK003 - Are the side-effect rules stated: no folder created, an existing empty folder left empty, the source unchanged? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the absence of any path in human and machine-readable output required? [Completeness, Spec §FR-003, US1/AC3]

## Requirement Clarity

- [x] CHK005 - Is "larger than" (not "at least") stated, so a project exactly at a limit imports? [Clarity, Spec §Edge Cases]
- [x] CHK006 - Is what is measured against the stored-song limit defined (the stored form)? [Clarity, Spec §Clarifications, FR-002]
- [x] CHK007 - Is the command-line exit status defined? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Are the rules for other formats consistent with the project rules (stored-song check for all, file sentence for projects)? [Consistency, Spec §Clarifications, FR-002]
- [x] CHK009 - Is the missing or unreadable project case kept separate from "too large"? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Are success criteria countable (cases refused, folders created, outputs with paths, fitting imports)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK011 - Is a planted revert required to make the test fail? [Measurability, Spec §FR-005, SC-004]

## Scenario Coverage

- [x] CHK012 - Are fitting large projects and ordinary old projects required to import exactly as before? [Coverage, Spec §FR-004, US2]
- [x] CHK013 - Is a too-large project given together with a journal covered? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK014 - Is it stated that the limits themselves do not change and stored songs are not re-read? [Assumption, Spec §Assumptions]
- [x] CHK015 - Is the temporary-folder-only use of large test files stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
