# Frozen Rules Checklist: The frozen checks Q1-Q8 score a planted song file

**Purpose**: Review whether the requirements keep the frozen rules complete, clear and testable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. The lead's brief asks the feature agent to review.

## Requirement Completeness

- [ ] CHK001 Is the exact source of the rules (commit, path, section) required? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the rule for a missing export, result file or log stated for all eight rows? [Completeness, Spec §FR-006]
- [ ] CHK003 Is a passing and a failing planted song required for every row and rule sentence? [Coverage, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 Is it clear what the second implementation may not share? [Clarity, Spec §FR-004]
- [ ] CHK005 Is every reading of an open point marked as a reading and not as a rule? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is it stated where values come from that the frozen text does not give? [Clarity, Spec §FR-008]

## Consistency and Measurability

- [ ] CHK007 Do the edge cases agree with the clarifications on unreadable files? [Consistency, Spec §Edge Cases]
- [ ] CHK008 Can "nothing added or loosened" be checked objectively? [Measurability, Spec §SC-003]
- [ ] CHK009 Is the behaviour defined when the implementations differ? [Exception Flow, Spec §FR-005]

## Dependencies and Assumptions

- [ ] CHK010 Are the limits of independence (Q1, one author) stated? [Assumption, Spec §FR-007, §Clarifications]
- [ ] CHK011 Is it stated that a run of record needs research's own freeze? [Assumption, Spec §Assumptions]
