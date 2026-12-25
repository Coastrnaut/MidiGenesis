# Text Truth Requirements Checklist: Storage cleanup says what it deletes

**Purpose**: Unit tests for the requirements of MG-4609
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Are all four wrong sentences named with their page lines? [Completeness, Spec §Facts] (reader T1R, 2026-12-24: right; professional.md:146, :164, :1037, :1117 read as cited)
- [x] CHK002 - Does the new wording name what is removed (version, draft branch, content) and what never is? [Completeness, Spec §Clarifications] (reader T1R, 2026-12-24: right, after the fix: the "never" list now covers every refusal the code makes)
- [x] CHK003 - Is the search for repeats on other pages required, with the phrases to search for? [Coverage, Spec §Edge Cases] (reader T1R, 2026-12-24: right, after the fix: the search is now the FR-005 test's scan of docs/guides and docs/cli/README.md, not a hand search; README.md:3118 "Nothing is deleted." is about picks and named as out of scope)

## Requirement Clarity

- [x] CHK004 - Is "content only that candidate used" clear to a reader without knowing the store? [Clarity, Spec §Clarifications] (reader T1R, 2026-12-24: right; "the stored content only that candidate used" reads plainly)
- [x] CHK005 - Is the list of refusal reasons in the new wording the same as the code's list? [Clarity, Spec §Facts] (reader T1R, 2026-12-24: right, after the fix: the old list left out decisions, other branches and shared content, storage_budget.cpp:200-219; the Facts list lacked `content_kept_elsewhere`; both fixed, and the confirmable left-over changes are not called "never")

## Requirement Consistency

- [x] CHK006 - Do the new sentences agree with the dialog's "permanent" line and the partly-merged paragraph? [Consistency, Spec §Facts, §Edge Cases] (reader T1R, 2026-12-24: right; storage_dialog.cpp:95)
- [x] CHK007 - Is "behaviour unchanged" consistent with every requirement? [Consistency, Spec §FR-004] (reader T1R, 2026-12-24: right; FR-004 now names the files that stay untouched and T009 lists the branch's changed files; the behaviour plant is never committed)

## Acceptance Criteria Quality

- [x] CHK008 - Is the pinning test defined so that a behaviour change or a text change turns it red? [Measurability, Spec §FR-005] (reader T1R, 2026-12-24: right, after the fix: OK only after every check, decided by exit status rather than the neighbour's pass pattern on the OK line, tests/workspace_alternatives.cmake:90; plants for a text and a behaviour change)
- [x] CHK009 - Is the planted fault tied to that test? [Measurability, Spec §SC-002] (reader T1R, 2026-12-24: right; each plant and its log named, tasks T008)

## Owner Gate

- [x] CHK010 - Is the dialog sentence written out in full and marked as waiting for the owner? [Gap, Spec §FR-003] (reader T1R, 2026-12-24: right; the sentence itself still waits for the owner's text)
- [x] CHK011 - Is it stated which part of AC-1 stays open until the owner answers? [Gap, Spec §Clarifications] (reader T1R, 2026-12-24: right; the dialog half)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
