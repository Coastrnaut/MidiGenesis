# Import Behaviour Checklist: a project import goes on when its journal holds no complete snapshot

**Purpose**: Review the quality of the MG-4054 requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality item met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is the outcome for a project plus a journal with no complete snapshot stated in full (exit code, main, branch, warning)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the outcome for a journal alone with no complete snapshot stated, including what happens to the target folder? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the outcome for an unreadable journal file stated, with and without a project? [Completeness, Spec §FR-004]
- [ ] CHK004 Are the text and `--json` reports both covered? [Completeness, Spec §US1/1-2]

## Requirement Clarity

- [ ] CHK005 Is the warning given word for word, and is "names the journal" defined (file name, not path)? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK006 Is "holds no complete snapshot" defined by a verdict a reader can find, not by judgement? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is the planted fault `journal-blocks-project` described precisely enough to know what the check must refuse? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 Do the spec, the contract and the quickstart use the same warning text? [Consistency]
- [ ] CHK009 Is the exit-5 meaning of MG-333 reconciled with the new behaviour without editing MG-333's folder? [Consistency, Spec §Assumptions]
- [ ] CHK010 Does the place of the warning in the report (after the project's own warnings) agree across spec and research? [Consistency, Spec §Edge Cases, research R3]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..SC-004 counts or exact codes a test can check? [Measurability]
- [ ] CHK012 Is "behaves as today" for a complete journal tied to a named existing test? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 Is a 0-byte journal beside a project covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is a journal damaged in the middle placed out of scope with a pointer to where it is handled? [Scope, Spec §Edge Cases]
- [ ] CHK015 Is it stated that neither the journal nor the project file is changed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [ ] CHK016 Is one test through the `midigenesis_ws import` command line required? [Coverage, Spec §FR-006]
- [ ] CHK017 Is offline running stated? [Spec §FR-006]

## Notes

- Items are reviewed one by one in the next commit.
