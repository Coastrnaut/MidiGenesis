# Truth and Privacy Checklist: An assistant hears when its plan is not the music any more

**Purpose**: Check the quality of the requirements for what the answers say about plan, notes and file, and for what they must not say
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to its reviewer. `[x]` means that the reviewer finds the requirement well written; it does not
mean that the work is done.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Are all stored edits that can part the plan from the notes covered? [Completeness, Spec §US1]
- [x] CHK002 (g34d) Is every state of the file (same, layout only, different, unusable, gone, private) given an outcome? [Completeness, Spec §Edge Cases]
- [x] CHK003 (g34d) Is it specified which calls are checked beyond the three named tools? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 (g34d) Is "the plan matches" defined by a comparison that can be repeated? [Clarity, Spec §FR-001]
- [x] CHK005 (g34d) Is the list of kinds of difference closed, with the case that none applies? [Clarity, Spec §FR-008]
- [x] CHK006 (g34d) Is the refusal's code given word for word? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK007 (g34d) Do the rules for a project and for a draft agree with the promise that no call uses old music unnoticed? [Consistency, Spec §FR-005, §FR-006, §SC-002]
- [x] CHK008 (g34d) Is "opening takes the changed file" consistent with "every draft is kept"? [Consistency, Spec §FR-007]

## Privacy and Limits

- [x] CHK009 (g34d) Is it stated that private marks refuse before any difference is told? [Coverage, Spec §FR-010]
- [x] CHK010 (g34d) Is it stated which contents of the file may never stand in an answer? [Coverage, Spec §FR-008]
- [x] CHK011 (g34d) Is the behaviour for text too long for one answer specified? [Edge Case, Spec §FR-002]

## Dependencies and Assumptions

- [x] CHK012 (g34d) Is the untouched resource summary named as a limit? [Assumption, Spec §Assumptions]
- [x] CHK013 (g34d) Is the effect of MG-4792 on "does not match" stated? [Dependency, Spec §Assumptions]
