# Review Checklist: MG-1310 erased words gone from the files

**Purpose**: Requirements quality for the expected copies, independence, timing, planted faults and scope before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Expected copies

- [x] CHK001 Is the set of allowed remaining copies defined exactly (stored drafts only)? [Clarity, Spec FR-001] - met by FR-001 (no copy outside the stored drafts).
- [x] CHK002 Is the draft-copy count rule defined for shared stored drafts? [Clarity, Spec Clarifications Q1, FR-002] - met by Clarifications Q1 (occurrences in the distinct stored drafts) and FR-002.
- [x] CHK003 Is a copy anywhere else required to fail? [Completeness, Spec FR-001] - met by FR-001 together with the plan R1 (any other occurrence fails).

## Independence and timing

- [x] CHK004 Is the byte comparison required to be independent of the database engine? [Clarity, Spec Edge Cases, FR-002] - met by Edge Cases (plain byte comparison, no query decides) and FR-002.
- [x] CHK005 Is the moment of the scan defined (after close), with the crash case scoped out? [Clarity, Spec Edge Cases] - met by Edge Cases (after close; crash before close is out of scope).
- [x] CHK006 Are both the database and the log files named as scanned? [Completeness, Spec US1 scenario 1] - met by US1 scenario 1 (database and log files).
- [x] CHK007 Are the words constrained so that no escaping or chance match changes the count? [Clarity, Spec Clarifications Q3, Edge Cases] - met by Clarifications Q3 and Edge Cases (ASCII, at least 24 bytes, no escaping).

## Flows

- [x] CHK008 Are the delete, keep, cancel and no-draft flows each given a scenario? [Coverage, Spec US1 scenarios 1-3 and 5] - met by US1 scenarios 1, 2, 3 and 5.
- [x] CHK009 Is the planted UI-only deletion defined with its expected failure? [Acceptance, Spec US1 scenario 4, FR-005] - met by US1 scenario 4 and FR-005.
- [x] CHK010 Is the second planted fault (skipped overwrite) consistent between the spec and the plan? [Consistency, Spec SC-003, plan research R3] - was not met: SC-003 required the skipped-overwrite plant to fail, while plan R3(b) allowed "not shown on this engine". SC-003 now makes it a reported sensitivity check, not a pass condition; the two now agree.

## Scope

- [x] CHK011 Is "no product change" stated, with stored songs replaying unchanged? [Scope, Spec FR-006] - met by FR-006.
- [x] CHK012 Is the draft-copy policy question recorded as an owner ruling instead of being decided here? [Assumption, Spec Assumptions] - met by Assumptions (draft removal needs an owner ruling; MG-450 contract).
- [x] CHK013 Is the missing ledger test name handled by a proposed name and AC text? [Traceability, Spec Assumptions] - met by Assumptions (proposed name backlog.cap_0024.ac01_erased_words_absent_db_wal and AC text from FR-001..005).
