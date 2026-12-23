# Feature Specification: One rejected job does not end a whole campaign

**Feature Branch**: `fix/campaign-export-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4180 (dependency MG-671; docs/lab/engineering/backlog/plan.md). Acceptance: "AC-1: the job is recorded as
rejected with its codes, the later jobs run, and the end names every rejected job [planted: the present stop] | AC-2: a
fault of the disk or the program still stops the campaign | AC-3: the exit code is not 0 when a job was rejected | AC-4:
continuing after a stop repeats nothing that is done".

Fault confirmed by reading the code at ddf6e82066: in a plain campaign (`midigenesis campaign`), when the best candidate
of a job is flagged by the campaign guard, the run returns `campaign.job_failed` ("no candidate passed the guards") at
src/evolution/campaign.cpp:164, so every later job is never run, and the rejected job is not in the checkpoint (a resume
runs it again). The staged campaign already ends only that job (`guard_rejected`) and goes on; it is not changed.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What status does the report give when every job ran but one was rejected? → A: `complete` (every job ran), with
  `jobsRejected` and a `rejected` list (id and codes); `jobsCompleted` counts the jobs with a song only.
- Q: Is a rejected job written as a song anyway? → A: No: no song, no repair and no fallback selection (MG-671's rule);
  only `jobs/<id>/result.json` with status `rejected` and the guard block.
- Q: Does the progress callback and the session count include a rejected job? → A: Yes: it ran in this session, so
  `ran=` counts it and the progress line reports it with status `rejected`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The later jobs run after a rejected job (Priority: P1)

A person runs an overnight campaign of three jobs. The second job's candidates all break the plan's recurrence ceiling.
In the morning the first and third jobs have their best songs; the second is recorded as rejected with the guard's codes,
and the end of the run names it.

**Why this priority**: today one rejected job loses the rest of the night.

**Independent Test**: `midigenesis campaign` on a three-job campaign whose second job has a recurrence ceiling of 0.

**Acceptance Scenarios**:

1. **Given** the campaign above, **When** it runs, **Then** jobs 1 and 3 have a best song, job 2 has a result file with
   status `rejected` and its codes and no song, the report lists job 2 as rejected, and the command names job 2 and its
   codes and exits 6.
2. **Given** a campaign with no rejected job, **When** it runs, **Then** its output, files and exit code 0 are as before.

---

### User Story 2 - Faults still stop the run (Priority: P1)

**Why this priority**: a fault of the disk or of the program must not be hidden as a rejection.

**Independent Test**: the same campaign with a job folder that cannot be written.

**Acceptance Scenarios**:

1. **Given** a campaign whose first job's song cannot be written, **When** it runs, **Then** it stops with the write
   error (exit 3) and no later job runs.
2. **Given** a job whose evolution produced no candidate at all, **When** it runs, **Then** it stops with
   `campaign.job_failed` as today (exit 6).

---

### User Story 3 - A resume repeats nothing (Priority: P2)

**Independent Test**: `midigenesis campaign --resume` on the finished folder of story 1.

**Acceptance Scenarios**:

1. **Given** the finished campaign of story 1, **When** it is resumed, **Then** no job runs again (`ran=0`), job 2 is still
   named as rejected and the exit code is 6.
2. **Given** a campaign stopped after the rejected job (`--max-jobs 2`), **When** it is resumed, **Then** only job 3 runs.

### Edge Cases

- Every job rejected: all are recorded, the report has no best job, exit 6.
- The guard off: nothing is rejected (MG-671 records flagged candidates); unchanged.
- A checkpoint written before this change has no rejected entries and is read as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the guard rejects a job's selected candidate, the campaign MUST record the job as rejected (its id,
  the guard's codes, the flagged count) in the checkpoint and in `jobs/<id>/result.json` (status `rejected`, the guard
  block, no song), and go on with the next job.
- **FR-002**: The campaign report MUST list every rejected job with its codes (`rejected`, `jobsRejected`; status
  `complete` when every job ran); the command MUST print one line per
  rejected job naming its id and codes, and exit 6 when any job of the campaign is rejected.
- **FR-003**: A write fault and a job without any candidate MUST still stop the campaign with their present codes.
- **FR-004**: A resume MUST NOT run again a job recorded as done or rejected.
- **FR-005**: A campaign with no rejected job MUST write the same checkpoint, result and report fields as before (the new
  fields appear only when a job is rejected).

### Key Entities

- **Rejected job**: a job entry with status `rejected`, the guard codes of its selected candidate and no song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the three-job campaign 2 of 3 jobs have songs, 1 is named rejected with at least one code, exit 6.
- **SC-002**: A resume of the finished campaign runs 0 jobs.
- **SC-003**: The write fault stops the campaign before job 2 (exit 3).
- **SC-004**: The existing campaign tests pass; MG-671's zero-ceiling case now reports the job rejected instead of
  stopping (the one changed expectation).

## Assumptions

- Exit 6 is the campaign's existing code for a failed job; reusing it keeps scripts that test for "not 0" working.
- The best job of the report is chosen among done jobs only.
- No change to the staged campaign, the guard rules or the MGL grammar; no provider is involved.
