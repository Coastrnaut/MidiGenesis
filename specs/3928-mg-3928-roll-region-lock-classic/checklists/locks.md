# Lock Requirements Checklist: Roll edits in a classic song are refused inside a region lock

**Purpose**: Requirement quality for refusing roll edits inside region locks in classic songs and song folders, the refusal
naming the lock, allowed edits unchanged, and the planted variant.
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are the edit kinds covered by the rule listed exhaustively (pitch, move, resize, velocity, delete, add) for both keyboard and mouse? [Completeness, Spec §US1] — met: US1 scenario 1 lists the eight edits (five keys, drag, start-edge drag, draw click)
- [x] CHK002 Are both storage modes (classic .mgproj and song folder) given explicit outcomes? [Completeness, Spec §US1, §US2] — met: US1 (classic) and US2 (song folder) with SC-001 and SC-002
- [x] CHK003 Is the content of the refusal (lock id, kind, reason, "nothing was changed") specified? [Completeness, Spec §FR-002] — met: FR-002 and Clarifications Q1 give the code and the text with id, kind and reason
- [x] CHK004 Is it stated what happens to undo history and the saved file after a refusal? [Completeness, Spec §FR-003] — met: FR-003 (no undo step, nothing saved)

## Requirement Clarity

- [x] CHK005 Is "material a region lock protects" tied to a defined rule rather than left open? [Clarity, Spec §FR-001] — met: FR-001 names MG-443 region-lock rule and MG-1559 aspects
- [x] CHK006 Are the allowed edits under time and edit locks stated precisely enough to tell refused from allowed? [Clarity, Spec §US1 scenarios 2-3] — met: US1 scenarios 2 and 3 name refused and allowed edits for each aspect
- [x] CHK007 Is the refusal code named as a product-facing diagnostic? [Clarity, Spec §Clarifications] — met: Clarifications Q1 and FR-002 (pianoroll.region_locked)

## Requirement Consistency

- [x] CHK008 Do the time and edit lock outcomes in the spec agree with MG-1559's stated aspects? [Consistency, Spec §US1, §Key Entities] — met: US1 scenarios 2-3 match MG-1559 (time = start and length, edit = pitch and velocity, add and delete refused by all)
- [x] CHK009 Is the command line's error code for the same refusal consistent with its other lock refusals? [Consistency, Spec §FR-005] — met: FR-005 and Clarifications Q1 (ws.service.locked, as for track and note locks)

## Acceptance Criteria Quality

- [x] CHK010 Are success criteria stated as countable outcomes (cases and expected results)? [Measurability, Spec §SC-001..003] — met: SC-001 (24 cases: 18 refused, 6 allowed), SC-002 (24), SC-003 (1 of 1)
- [x] CHK011 Is the planted variant's expected failure measurable? [Measurability, Spec §US3, §SC-003] — met: US3 scenario 1 and SC-003 (the planted run breaks the lock for at least one edit)

## Scenario and Edge Case Coverage

- [x] CHK012 Are mixed edits (protected and unprotected notes together) addressed? [Edge Case, Spec §Edge Cases] — met: Edge Cases bullet 1 (refused as a whole)
- [x] CHK013 Are notes that start before the lock but sound into it addressed? [Edge Case, Spec §Edge Cases] — met: Edge Cases bullet 3 (sounding interval)
- [x] CHK014 Is the unreadable-lock case (fail closed) addressed? [Edge Case, Spec §Edge Cases] — met: Edge Cases bullet 4 (region:malformed, fail closed)
- [x] CHK015 Is the treatment of undo and redo stated? [Coverage, Spec §Assumptions] — met: Assumptions bullet 3 (undo and redo not refused)

## Non-Functional, Dependencies and Scope

- [x] CHK016 Is it stated that menus, shortcuts, file formats and stored projects stay unchanged? [Non-Functional, Spec §FR-007] — met: FR-007
- [x] CHK017 Are the predecessors and the out-of-scope document paths named, with where they will be handled? [Dependency, Spec §Assumptions] — met: header predecessors MG-443, MG-1559, MG-413; Assumptions bullet 2 (separate ledger id: MG-3931)

## Notes

- `/speckit-implement` reads checklist state but does not change it.
