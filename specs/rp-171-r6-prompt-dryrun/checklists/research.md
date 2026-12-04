# Research-only Requirements Checklist: Round 6 prompt dry-run (RP-171)

**Purpose**: Merge-gate review of requirement quality (completeness, clarity, existence, traceability, no product change)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are the six sampled sections named by R6 id, with the a0, T30 and experiment choices stated? [Completeness, Spec §FR-001, Assumptions]
- [x] CHK002 - Are all five checked properties (existence, provision, testability, contradiction, completability) defined? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the content of a finding record (section, property, evidence, class, fix, check) specified? [Completeness, Spec §FR-003, Key Entities]
- [x] CHK004 - Is the required content of status.md (findings, fixes, checks, counts, git status) specified? [Completeness, Spec §FR-003, §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "template-wide" defined so the need for a validator check is decidable? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the code baseline for existence checks named (origin/main after fetch)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "marked new" defined (created by the feature itself or by a predecessor in the closure)? [Clarity, Spec §US1 Independent Test]

## Requirement Consistency

- [x] CHK008 - Is the fix route for an unowned decision (new feature, never a lead step) consistent with the Round 6 rule that every feature is agent-completable? [Consistency, Spec §FR-009]
- [x] CHK009 - Do the write boundaries (generator, re-render, spec dir) agree between spec FR-004/FR-007 and plan Constraints? [Consistency]

## Existence and Traceability

- [x] CHK010 - Does every finding cite evidence that can be re-checked (path, commit or command)? [Traceability, research.md]
- [x] CHK011 - Does each acceptance scenario map to a verification step in quickstart.md or a task? [Traceability]
- [x] CHK012 - Is every validator check traceable to the finding it guards? [Traceability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are edge cases for unmerged branches, accidental batch ordering and changed counts covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is the negative case (defect reintroduced makes the validator fail) specified for template-wide checks? [Coverage, Spec §US2]

## Constraints (no product change)

- [x] CHK015 - Is the ban on product edits, MG ids, commits and provider or network calls stated? [Constraint, Spec §FR-007]
- [x] CHK016 - Is the handling of other agents' untracked files stated? [Constraint, Spec §Edge Cases]
- [x] CHK017 - Is SC-004 measurable from `git status --short`? [Measurability, Spec §SC-004]
