# Stop and Limits Checklist: A stopped campaign keeps its work, and plans are read by one rule

**Purpose**: Check whether the requirements for stopping, for the plan limits and for old plans are complete and clear
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that an outside reader found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is it specified what stays and what is discarded after a stop, for finished, rejected and running jobs? [Completeness, Spec §FR-002, Edge Cases]
- [ ] CHK002 Are the text, the place and the exit code after a stop all specified? [Completeness, Spec §FR-004, Visible wording]
- [ ] CHK003 Is every reader of a plan named with the way it loads? [Completeness, Spec §Who reads a plan how]
- [ ] CHK004 Is the size limit that `compile` gets for JSON stated together with the change from today? [Completeness, Spec §Edge Cases, Clarifications]

## Requirement Clarity

- [ ] CHK005 Is it unambiguous when a campaign stops after the first Ctrl+C? [Clarity, Spec §FR-001]
- [ ] CHK006 Is "value" defined so that two people count the same number in a plan? [Clarity, Spec §Words]
- [ ] CHK007 Is the outermost depth stated, so that "32 deep" has one meaning? [Clarity, Spec §US2-3]
- [ ] CHK008 Is "old plan" defined? [Clarity, Spec §Words]

## Requirement Consistency

- [ ] CHK009 Do the exit codes for a stop, for `--max-jobs` and for the time limit fit together? [Consistency, Spec §FR-004, Edge Cases]
- [ ] CHK010 Do "same loading" in FR-008 and the unchanged readers of the table contradict each other? [Consistency, Spec §FR-008]
- [ ] CHK011 Is the unchanged general JSON limit consistent with the limits of plans inside a project file? [Consistency, Spec §FR-007, US2-4]

## Acceptance Criteria Quality

- [ ] CHK012 Can "the same songs" after a stop and a resume be measured? [Measurability, Spec §SC-002]
- [ ] CHK013 Does each requirement have a test and a planted fault, or a reason why there is none? [Acceptance Criteria, Spec §Tests and planted faults]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are a stop before the first job, during a later generation and after the last job covered? [Coverage, Spec §US1-4, Edge Cases]
- [ ] CHK015 Is a second Ctrl+C specified for all platforms? [Coverage, Spec §FR-001, Clarifications]
- [ ] CHK016 Is it specified what a program without a console does? [Gap]
- [ ] CHK017 Are the upgrade notes of a plan with a full list of findings covered? [Edge Case, Contract §6]

## Dependencies and Assumptions

- [ ] CHK018 Is it documented why other long commands don't stop this way? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads these boxes but doesn't change them.
