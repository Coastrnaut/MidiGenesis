# History and Branch Requirements Quality Checklist: MG-2968

**Purpose**: Unit tests for the requirements of the view-switch journey across sessions
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all record kinds that a switch must not write listed? [Completeness, Spec §US1, Data model]
- [x] CHK002 - Is "across sessions" defined (close and reopen the same file)? [Clarity, Spec §Assumptions]
- [x] CHK003 - Is each of the six capabilities named by the full review covered by a requirement? [Completeness, Spec §FR-002..FR-008]
- [x] CHK004 - Is what "the view switch" means, and why no window test is needed, stated? [Scope, Spec §Clarifications, §Assumptions]

## Requirement Clarity

- [x] CHK005 - Is "the same conflict table" defined by its fields (key, title, values, options)? [Clarity, Spec §US2.1, Contract S4]
- [x] CHK006 - Is the result of promotion stated exactly (one branch, head = candidate, one decision, no head moves)? [Clarity, Spec §FR-007]
- [x] CHK007 - Is the cleanup preview's allowed scope stated (eligible assistant candidates; no person's version)? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK008 - Do the clarifications, FR-007/FR-008 and the contract agree after the wording correction? [Consistency]
- [x] CHK009 - Does "restore appends one version to the active branch" agree with MG-386 (restore never rewrites)? [Consistency, Spec §FR-005]

## Acceptance Criteria and Evidence

- [x] CHK010 - Is every FR mapped to a contract step and the one named test? [Traceability, Contract]
- [x] CHK011 - Are the success criteria countable (0 records, 1 version, 100% undo states)? [Measurability, Spec §SC]
- [x] CHK012 - Is the planted writing switch described with how it is caught? [Coverage, Spec §Clarifications, SC-005]

## Edge Cases and Scope

- [x] CHK013 - Are switches to the same, unknown and archived branches covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is "no product change, no schema or golden change" stated? [Scope, Spec §FR-009]
- [x] CHK015 - Is the dependency on passed MG-379/382/384-389 stated without editing their specs? [Dependency, Spec §Design basis]
