# Governance Check Requirements Quality Checklist: MG-965 reconciliation and thin wrapper replacement

**Purpose**: Validate that the census, reconciliation and Paper v1 requirements are complete, clear and testable before tasks
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item satisfied; it says nothing about implementation.

## Requirement Completeness

- [ ] CHK001 Is the set of files the census must cover defined precisely (which extensions, tracked vs untracked)? [Completeness, Spec §FR-003, Assumptions]
- [ ] CHK002 Are all defect kinds the census check reports enumerated? [Completeness, Spec §FR-004]
- [ ] CHK003 Are all five MG-965 tasks and the columns of their reconciliation rows specified? [Completeness, Spec §FR-001]
- [ ] CHK004 Is the approved exception set listed exhaustively, including the not-yet-active documentation exception? [Completeness, Spec §FR-005]
- [ ] CHK005 Are the required contents of the Paper v1 comparison report specified for both active and not-active functions? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 Is "consumer" defined so two reviewers would list the same files? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the hash form of the reconciliation record (bytes, line endings) defined so it is the same on every platform? [Clarity, Gap]
- [ ] CHK008 Is the meaning of each census class (native, exception, pending, historical) defined with what its successor field must hold? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK009 Is the "no Python deleted" rule consistent between FR-009, the clarifications and the plan scope "thin wrappers replaced"? [Consistency, Spec §FR-009]
- [ ] CHK010 Is the requirement that checks run without Python consistent with the one-off Paper v1 comparison that runs the research script? [Consistency, Spec §FR-011, §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 Does every defect kind of FR-004 and the reconciliation and retention checks have a planted negative case in the requirements? [Measurability, Spec §FR-008, §SC-002]
- [ ] CHK012 Are the success criteria countable on the real tree (rows, defects, tasks)? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are package markers, untracked files and files under out/ addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the behaviour defined when an input data file cannot be read (distinct from a defect)? [Exception Flow, Gap]

## Non-Functional and Preservation

- [ ] CHK015 Are the files that must stay byte-unchanged named (MG-965 folder, registration/deviation, frozen records, Paper v1)? [Completeness, Spec §FR-010, §SC-005]
- [ ] CHK016 Are offline operation, no process start and never reading the holdout stated for every check? [Coverage, Spec §FR-011]
- [ ] CHK017 Is a runtime bound given for the census check on the real tree? [Non-Functional, Gap]

## Dependencies & Assumptions

- [ ] CHK018 Are the successor MG ids and the dependency on MG-1015/MG-1081 stated? [Dependency, Spec §Input, §Assumptions]
