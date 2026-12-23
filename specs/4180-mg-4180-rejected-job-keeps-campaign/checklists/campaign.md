# Requirements Quality Checklist: rejected job keeps the campaign (MG-4180)

**Purpose**: Unit tests for the requirements of recording a rejected job and going on (report, exit code, resume, faults)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement's quality met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Is every place a rejected job is recorded named (checkpoint, result file, report, command output)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is it stated what a rejected job leaves out (no song, no repair, no fallback)? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are the faults that still stop the campaign listed by kind, with their exit codes? [Completeness, Spec §FR-003, Story 2]

## Requirement Clarity

- [ ] CHK004 - Is "names every rejected job" defined as a countable output (one line per job with its codes)? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is the exit code for a rejected job given as one number, also for a resume that runs nothing? [Clarity, Spec §FR-002, Story 3]
- [ ] CHK006 - Are the meanings of `jobsCompleted` and `jobsRejected` stated so they cannot overlap? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Do the report status and the exit code agree for a campaign where every job ran but one was rejected? [Consistency, Spec §Clarifications, §FR-002]
- [ ] CHK008 - Is the staged campaign's existing behaviour stated as unchanged, so the two campaign kinds do not conflict? [Consistency, Spec §Input, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK009 - Can SC-001..SC-003 be judged from files and exit codes alone? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK010 - Is the one changed expectation of an existing test named? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is a resume after a stop that came after the rejected job covered? [Coverage, Spec Story 3 AC2]
- [ ] CHK012 - Are the all-rejected and guard-off cases addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is the reading of a checkpoint written before this change covered? [Edge Case, Spec §Edge Cases, §FR-005]

## Dependencies and Assumptions

- [ ] CHK014 - Is the dependency on MG-671's guard verdict and codes stated? [Dependency, Spec §Input]
- [ ] CHK015 - Is the reuse of exit 6 justified as an assumption? [Assumption, Spec §Assumptions]
