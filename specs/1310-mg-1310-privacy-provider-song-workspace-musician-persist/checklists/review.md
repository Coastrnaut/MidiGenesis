# Review Checklist: MG-1310 erased words gone from the files

**Purpose**: Requirements quality for the expected copies, independence, timing, planted faults and scope before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Expected copies

- [ ] CHK001 Is the set of allowed remaining copies defined exactly (stored drafts only)? [Clarity, Spec FR-001]
- [ ] CHK002 Is the draft-copy count rule defined for shared stored drafts? [Clarity, Spec Clarifications Q1, FR-002]
- [ ] CHK003 Is a copy anywhere else required to fail? [Completeness, Spec FR-001]

## Independence and timing

- [ ] CHK004 Is the byte comparison required to be independent of the database engine? [Clarity, Spec Edge Cases, FR-002]
- [ ] CHK005 Is the moment of the scan defined (after close), with the crash case scoped out? [Clarity, Spec Edge Cases]
- [ ] CHK006 Are both the database and the log files named as scanned? [Completeness, Spec US1 scenario 1]
- [ ] CHK007 Are the words constrained so that no escaping or chance match changes the count? [Clarity, Spec Clarifications Q3, Edge Cases]

## Flows

- [ ] CHK008 Are the delete, keep, cancel and no-draft flows each given a scenario? [Coverage, Spec US1 scenarios 1-3 and 5]
- [ ] CHK009 Is the planted UI-only deletion defined with its expected failure? [Acceptance, Spec US1 scenario 4, FR-005]
- [ ] CHK010 Is the second planted fault (skipped overwrite) consistent between the spec and the plan? [Consistency, Spec SC-003, plan research R3]

## Scope

- [ ] CHK011 Is "no product change" stated, with stored songs replaying unchanged? [Scope, Spec FR-006]
- [ ] CHK012 Is the draft-copy policy question recorded as an owner ruling instead of being decided here? [Assumption, Spec Assumptions]
- [ ] CHK013 Is the missing ledger test name handled by a proposed name and AC text? [Traceability, Spec Assumptions]
