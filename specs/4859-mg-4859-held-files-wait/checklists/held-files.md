# Held Files Checklist: A file that another program holds is waited for, not called damaged

**Purpose**: Review whether the requirements for waiting, refusing and booking are complete, clear and measurable
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer found the requirements-quality criterion satisfied; it does not mean that implementation work is complete.

## Requirement Completeness

- [ ] CHK001 Is every kind of save and folder rename that waits named? [Completeness, Spec §FR-004]
- [ ] CHK002 Are the exact words, codes and exit codes of each refusal given? [Completeness, Spec §US1, New wording]

## Requirement Clarity

- [ ] CHK003 Is it clear which limit counts where (5 s, 1 s, and the limits of MG-5245)? [Clarity, Clarifications, Edge Cases]
- [ ] CHK004 Is it clear which writers get the longer wait and that all others keep theirs? [Clarity, Spec §FR-006, §FR-007]

## Requirement Consistency

- [ ] CHK005 Do the texts for a held song agree with those of MG-4909 for a busy or unreadable song? [Consistency, Edge Cases]
- [ ] CHK006 Do the limits agree with MG-5245 and with the ledger's sentence about 5 s, or is the difference named? [Consistency, Clarifications, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK007 Can the waits and the unchanged bytes be measured? [Measurability, Spec §SC-001 to §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are a file held only against writing, a hold after an upgrade and a held journal specified? [Coverage, Spec §US1, Edge Cases]
- [ ] CHK009 Are the limits on Linux and macOS, the untried real programs and the part left to MG-4747 stated? [Coverage, Assumptions, Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
