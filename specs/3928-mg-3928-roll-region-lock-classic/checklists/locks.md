# Lock Requirements Checklist: Roll edits in a classic song are refused inside a region lock

**Purpose**: Requirement quality for refusing roll edits inside region locks in classic songs and song folders, the refusal
naming the lock, allowed edits unchanged, and the planted variant.
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are the edit kinds covered by the rule listed exhaustively (pitch, move, resize, velocity, delete, add) for both keyboard and mouse? [Completeness, Spec §US1]
- [ ] CHK002 Are both storage modes (classic .mgproj and song folder) given explicit outcomes? [Completeness, Spec §US1, §US2]
- [ ] CHK003 Is the content of the refusal (lock id, kind, reason, "nothing was changed") specified? [Completeness, Spec §FR-002]
- [ ] CHK004 Is it stated what happens to undo history and the saved file after a refusal? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 Is "material a region lock protects" tied to a defined rule rather than left open? [Clarity, Spec §FR-001]
- [ ] CHK006 Are the allowed edits under time and edit locks stated precisely enough to tell refused from allowed? [Clarity, Spec §US1 scenarios 2-3]
- [ ] CHK007 Is the refusal code named as a product-facing diagnostic? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 Do the time and edit lock outcomes in the spec agree with MG-1559's stated aspects? [Consistency, Spec §US1, §Key Entities]
- [ ] CHK009 Is the command line's error code for the same refusal consistent with its other lock refusals? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK010 Are success criteria stated as countable outcomes (cases and expected results)? [Measurability, Spec §SC-001..003]
- [ ] CHK011 Is the planted variant's expected failure measurable? [Measurability, Spec §US3, §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are mixed edits (protected and unprotected notes together) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Are notes that start before the lock but sound into it addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the unreadable-lock case (fail closed) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Is the treatment of undo and redo stated? [Coverage, Spec §Assumptions]

## Non-Functional, Dependencies and Scope

- [ ] CHK016 Is it stated that menus, shortcuts, file formats and stored projects stay unchanged? [Non-Functional, Spec §FR-007]
- [ ] CHK017 Are the predecessors and the out-of-scope document paths named, with where they will be handled? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change it.
