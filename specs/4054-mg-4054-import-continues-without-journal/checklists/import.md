# Import Behaviour Checklist: a project import goes on when its journal holds no complete snapshot

**Purpose**: Review the quality of the MG-4054 requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the outcome for a project plus a journal with no complete snapshot stated in full (exit code, main, branch, warning)? [Completeness, Spec §FR-001, §FR-002] Note: FR-001 (exit 0, project alone, warning) and FR-002 (no branch); US1/1.
- [x] CHK002 Is the outcome for a journal alone with no complete snapshot stated, including what happens to the target folder? [Completeness, Spec §FR-003] Note: FR-003 and US2/1 (exit 5, folder absent).
- [x] CHK003 Is the outcome for an unreadable journal file stated, with and without a project? [Completeness, Spec §FR-004] Note: FR-004 and US2/2.
- [x] CHK004 Are the text and `--json` reports both covered? [Completeness, Spec §US1/1-2] Note: US1/1 (text) and US1/2 (--json); contract.

## Requirement Clarity

- [x] CHK005 Is the warning given word for word, and is "names the journal" defined (file name, not path)? [Clarity, Spec §FR-001, Clarifications] Note: FR-001 text and Clarifications Q1 (file name).
- [x] CHK006 Is "holds no complete snapshot" defined by a verdict a reader can find, not by judgement? [Clarity, Spec §Assumptions] Note: Assumptions item 1: the reader's ws.import.journal verdict.
- [x] CHK007 Is the planted fault `journal-blocks-project` described precisely enough to know what the check must refuse? [Clarity, Spec §FR-006] Note: FR-006: the old result, exit 5 for project plus torn journal.

## Requirement Consistency

- [x] CHK008 Do the spec, the contract and the quickstart use the same warning text? [Consistency] Note: FR-001, contract and quickstart step 1 share the text.
- [x] CHK009 Is the exit-5 meaning of MG-333 reconciled with the new behaviour without editing MG-333's folder? [Consistency, Spec §Assumptions] Note: Assumptions item 2; contract header.
- [x] CHK010 Does the place of the warning in the report (after the project's own warnings) agree across spec and research? [Consistency, Spec §Edge Cases, research R3] Note: Edge Cases item 3 and research R3 both say after the project's warnings.

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..SC-004 counts or exact codes a test can check? [Measurability] Note: SC-001..SC-004 are counts and codes.
- [x] CHK012 Is "behaves as today" for a complete journal tied to a named existing test? [Measurability, Spec §SC-003] Note: fixed in this review: SC-003 names importProjectAndJournal.

## Scenario and Edge Case Coverage

- [x] CHK013 Is a 0-byte journal beside a project covered? [Edge Case, Spec §Edge Cases] Note: Edge Cases item 1.
- [x] CHK014 Is a journal damaged in the middle placed out of scope with a pointer to where it is handled? [Scope, Spec §Edge Cases] Note: Edge Cases item 2 (G2, MG-3913).
- [x] CHK015 Is it stated that neither the journal nor the project file is changed? [Edge Case, Spec §Edge Cases] Note: Edge Cases item 4.

## Non-Functional and Dependencies

- [x] CHK016 Is one test through the `midigenesis_ws import` command line required? [Coverage, Spec §FR-006] Note: FR-006 and Assumptions item 3.
- [x] CHK017 Is offline running stated? [Spec §FR-006] Note: FR-006 "runs offline with no provider".

## Notes

- Reviewed one by one on 2026-12-22: 16 met as written, 1 (CHK012) met after a spec fix in the same commit.
