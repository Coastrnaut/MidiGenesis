# Truth and Privacy Checklist: An assistant hears when its plan is not the music any more

**Purpose**: Check the quality of the requirements for what the answers say about plan, notes and file, and for what they must not say
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to its reviewer. `[x]` means that the reviewer finds the requirement well written; it does not
mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all stored edits that can part the plan from the notes covered? [Completeness, Spec §US1]
- [ ] CHK002 Is every state of the file (same, layout only, different, unusable, gone, private) given an outcome? [Completeness, Spec §Edge Cases]
- [ ] CHK003 Is it specified which calls are checked beyond the three named tools? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "the plan matches" defined by a comparison that can be repeated? [Clarity, Spec §FR-001]
- [ ] CHK005 Is the list of kinds of difference closed, with the case that none applies? [Clarity, Spec §FR-008]
- [ ] CHK006 Is the refusal's code given word for word? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 Do the rules for a project and for a draft agree with the promise that no call uses old music unnoticed? [Consistency, Spec §FR-005, §FR-006, §SC-002]
- [ ] CHK008 Is "opening takes the changed file" consistent with "every draft is kept"? [Consistency, Spec §FR-007]

## Privacy and Limits

- [ ] CHK009 Is it stated that private marks refuse before any difference is told? [Coverage, Spec §FR-010]
- [ ] CHK010 Is it stated which contents of the file may never stand in an answer? [Coverage, Spec §FR-008]
- [ ] CHK011 Is the behaviour for text too long for one answer specified? [Edge Case, Spec §FR-002]

## Dependencies and Assumptions

- [ ] CHK012 Is the untouched resource summary named as a limit? [Assumption, Spec §Assumptions]
- [ ] CHK013 Is the effect of MG-4792 on "does not match" stated? [Dependency, Spec §Assumptions]
