# Build Requirements Quality Checklist: Note-level section locks and declared scope

**Purpose**: Merge-gate review of the requirements of MG-655 (R6-029), build domain set
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is
complete. `/speckit-implement` reads this state but does not change markers.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including at least one negative (refused) case? [Completeness, Spec §User Stories 1-3]
- [x] CHK002 - Are the change kinds covered by section-lock note protection on the commit path enumerated? [Completeness, Spec §FR-001]
- [x] CHK003 - Are added, removed, moved and altered notes all named as protected changes, on both paths? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK004 - Is the content of the dropped-note report (which ids, order, when empty) specified? [Completeness, Spec §FR-003, Key Entities]
- [x] CHK005 - Are all malformed declared-scope forms listed with their refusal code? [Completeness, Spec §US3 scenario 4, §FR-007]
- [x] CHK006 - Is the behaviour of a change without a declared scope specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK007 - Is "inside a locked section" defined measurably (sounding interval versus bar range, boundary at the section start)? [Clarity, Spec §Edge Cases, §FR-001]
- [x] CHK008 - Is "in scope" defined for a note that moves across the scope boundary or between tracks? [Clarity, Spec §FR-005, §Edge Cases]
- [x] CHK009 - Are success criteria stated as countable outcomes (percentages, zero changed notes, head unchanged)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK010 - Is the bound on note ids listed in a refusal message stated? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK011 - Do the Clarifications (old projects, check locations, offline) agree with FR-004, FR-010 and FR-011? [Consistency, Spec §Clarifications]
- [x] CHK012 - Do plan Assumptions A1-A8 agree with the spec's edge cases and assumptions (note grain, notes-only scope, not persisted)? [Consistency, Plan §Assumptions]
- [x] CHK013 - Is the in-scope rule for declared scopes identical to the merge-scope rule used in FR-009? [Consistency, Spec §FR-005, §FR-009]

## Error and Exit-Code Semantics

- [x] CHK014 - Is every refusal mapped to one named diagnostic code, distinguishing malformed scope from out-of-scope change? [Clarity, Spec §FR-002, §FR-006, §FR-007, §FR-009]
- [x] CHK015 - Is it stated that no new CLI exit code is introduced and existing codes keep their meaning? [Consistency, Plan §Technical Context, §Assumptions A5]
- [x] CHK016 - Is it specified that a refused change stores nothing (head unchanged)? [Completeness, Spec §US1, §US3]

## Traceability

- [x] CHK017 - Does every acceptance scenario map to one of the named tests `core.r6_section_lock_notes` or `core.r6_declared_scope`? [Traceability, Spec §User Stories]
- [x] CHK018 - Is the evidence location for the named test logs specified? [Traceability, Spec §SC-005]

## Constraints

- [x] CHK019 - Are the Qt-free core and offline (zero outbound connections, 0 USD) constraints stated? [Constraint, Spec §FR-011]
- [x] CHK020 - Is it stated that no stored project data, credentials or transcripts are written by the feature (declared scope not persisted, no migration)? [Constraint, Spec §FR-010, §Assumptions]

## Notes

- Out of scope per preamble P2: Debug builds, provider calls, paper edits, ledger writes, pushes.
