# Requirements Quality Checklist: rejected job keeps the campaign (MG-4180)

**Purpose**: Unit tests for the requirements of recording a rejected job and going on (report, exit code, resume, faults)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement's quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is every place a rejected job is recorded named (checkpoint, result file, report, command output)? [Completeness, Spec §FR-001, §FR-002] — Met: FR-001 (checkpoint, result file), FR-002 (report, command).
- [x] CHK002 - Is it stated what a rejected job leaves out (no song, no repair, no fallback)? [Completeness, Spec §Clarifications] — Met: Clarification 2: no song, no repair, no fallback.
- [x] CHK003 - Are the faults that still stop the campaign listed by kind, with their exit codes? [Completeness, Spec §FR-003, Story 2] — Met: FR-003 and Story 2: write fault exit 3, no candidate campaign.job_failed exit 6.

## Requirement Clarity

- [x] CHK004 - Is "names every rejected job" defined as a countable output (one line per job with its codes)? [Clarity, Spec §FR-002] — Met: FR-002 amended: one line per job with id and codes.
- [x] CHK005 - Is the exit code for a rejected job given as one number, also for a resume that runs nothing? [Clarity, Spec §FR-002, Story 3] — Met: FR-002 and Story 3 AC1: exit 6, also on a resume.
- [x] CHK006 - Are the meanings of `jobsCompleted` and `jobsRejected` stated so they cannot overlap? [Clarity, Spec §Clarifications] — Met: Clarification 1: jobsCompleted counts jobs with a song; jobsRejected the rest.

## Requirement Consistency

- [x] CHK007 - Do the report status and the exit code agree for a campaign where every job ran but one was rejected? [Consistency, Spec §Clarifications, §FR-002] — Met: Clarification 1 and FR-002: status complete (every job ran) and exit 6 (one was rejected) are stated together.
- [x] CHK008 - Is the staged campaign's existing behaviour stated as unchanged, so the two campaign kinds do not conflict? [Consistency, Spec §Input, §Assumptions] — Met: Input and Assumptions: staged campaign unchanged.

## Acceptance Criteria Quality

- [x] CHK009 - Can SC-001..SC-003 be judged from files and exit codes alone? [Measurability, Spec §SC-001..SC-003] — Met: SC counts jobs with songs, rejected names, ran= and exit codes.
- [x] CHK010 - Is the one changed expectation of an existing test named? [Measurability, Spec §SC-004] — Met: SC-004 names MG-671 zero-ceiling case.

## Scenario and Edge Case Coverage

- [x] CHK011 - Is a resume after a stop that came after the rejected job covered? [Coverage, Spec Story 3 AC2] — Met: Story 3 AC2.
- [x] CHK012 - Are the all-rejected and guard-off cases addressed? [Edge Case, Spec §Edge Cases] — Met: Edge Cases: all rejected, guard off.
- [x] CHK013 - Is the reading of a checkpoint written before this change covered? [Edge Case, Spec §Edge Cases, §FR-005] — Met: Edge Cases and FR-005.

## Dependencies and Assumptions

- [x] CHK014 - Is the dependency on MG-671's guard verdict and codes stated? [Dependency, Spec §Input] — Met: Input: dependency MG-671.
- [x] CHK015 - Is the reuse of exit 6 justified as an assumption? [Assumption, Spec §Assumptions] — Met: Assumptions: exit 6 is the existing failed-job code.
