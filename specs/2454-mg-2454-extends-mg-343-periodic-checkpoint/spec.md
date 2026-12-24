# Feature Specification: MG-2454 Extends MG-343 Periodic checkpoint

**Feature Branch**: `feat/spec-ahead-4` (spec directory `2454-mg-2454-extends-mg-343-periodic-checkpoint`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..analyze only, no implementation in this run)

**Input**: User description: "MG-2454 Extends MG-343 Periodic checkpoint (rule-8 addition to the passed MG-343; source
R8-181, CX013-0142, codex-wave-009:358/359). Residual after MG-343: (AC-1) the recovery report shows the recovered
draft's age (the checkpoint time) apart from the time of the saved score (the head version), test backlog.r8_181.ac01;
(AC-2) each item restored from a session checkpoint shows the checkpoint time it came from, test backlog.r8_181.ac02;
(AC-3) after the person resumes a session a checkpoint is written at once, so the recovery point is after the resume, test
backlog.r8_181.ac03.
Each test fails on a planted run with MG-343 behaviour reverted to its passed state."

**Builds on**: MG-343 (periodic checkpoint, pass), MG-346 (startup recovery scan), MG-370 (pause and resume). Rule 8:
MG-343 itself is not reopened; this id adds the residual the full review found (r8-full-review-1:182, partial).

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: recommended documented defaults under the owner's standing instruction (decisions 311 and
323), not owner approvals. No owner blocker.

- Q: Where is the per-item checkpoint time shown, in the recovery report or only after the person recovers? → A: In the
  recovery report: every draft key of the latest checkpoint is listed with that checkpoint's id and time, so the person
  sees it before choosing; the same list is what a recover restores.
- Q: Which resumes write the post-resume checkpoint? → A: Only the person's resume of a paused or pausing session
  (the pause and resume control); automatic restart rules during recovery write none, since nothing sends or resumes there.
- Q: How precise is the draft age? → A: Whole seconds of the stored UTC times; equal to the second is "same time".
- Q: Is the draft age measured against the saved score or against the current clock? → A: Against the saved score
  (the head version's stored time); the age against "now" is left to the display split, which reads both stored times.

### Session 2026-12-23

- Q: Which test proves AC-3 (independent reader aa4d)? → A: `backlog.r8_181.ac03`: after the person resumes a session a
  checkpoint is written at once; its planted mode reverts to the MG-343 behaviour.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I can tell how old the recovered draft is (Priority: P1)

After a crash the musician reopens the song. The recovery report shows two separate times: when the saved score (the
current head version) was stored and when the unsaved draft text was last checkpointed. The musician can tell whether
the draft is newer than the saved score and by how much, before choosing to recover it.

**Why this priority**: Without the two times a musician cannot judge whether the draft is worth recovering, and may
mistake an old draft for recent work.

**Independent Test**: Store a version at time T1, checkpoint a draft at a later time T2, then scan for recovery: the
report names both times, they differ, and the draft age (T2 compared with the head time) is reported. Planted fault:
the report without the draft time (MG-343 as passed) fails the test.

**Acceptance Scenarios**:

1. **Given** a head stored at T1 and a draft checkpoint at T2 > T1, **When** recovery is scanned, **Then** the report
   holds the head time T1, the draft checkpoint time T2 and states that the draft is newer than the saved score.
2. **Given** a draft checkpoint at T2 older than the head stored at T1 (versions stored after the checkpoint), **When**
   recovery is scanned, **Then** the report states that the draft is older than the saved score.
3. **Given** no checkpoint at all, **When** recovery is scanned, **Then** the report holds the head time only and no
   draft time (the old route).

---

### User Story 2 - Each restored item says which checkpoint it came from (Priority: P1)

When drafts are restored from a session checkpoint (MGL editor text, composer session record, studio view), each
restored item is listed with the checkpoint time it came from, so the musician sees exactly which point in time each
item reflects.

**Why this priority**: One recovery can restore several items; a single time for all of them hides which item is
stale.

**Independent Test**: Checkpoint two draft keys, restore them, check that each restored item carries the creation time
of the checkpoint record it was read from. Planted fault: restored items without a time fail the test.

**Acceptance Scenarios**:

1. **Given** a checkpoint at T2 holding two draft keys, **When** the drafts are restored, **Then** both restored items
   list time T2 and the checkpoint id.
2. **Given** a checkpoint with no drafts, **When** recovery runs, **Then** the restored-item list is empty (not an error).

---

### User Story 3 - Resuming a session moves the recovery point to the resume (Priority: P2)

When the musician resumes a paused or interrupted session, a checkpoint is written at once. If the studio stops right
after the resume, the next recovery starts from the resumed state, not from the older pause checkpoint.

**Why this priority**: Without it the latest checkpoint after a resume still describes the paused state, so a crash
after resume is reported against the wrong boundary.

**Independent Test**: Pause a session (stage checkpoint written), resume it, check that a new stage checkpoint later
than the pause checkpoint exists and is the latest checkpoint of the branch. Planted fault: resume without the
checkpoint fails the test.

**Acceptance Scenarios**:

1. **Given** a paused session, **When** the person resumes it, **Then** a checkpoint is written in the same resume and
   is the branch's latest checkpoint.
2. **Given** a read-only workspace, **When** resume is asked, **Then** it is refused as before and no checkpoint is written.
3. **Given** the checkpoint cannot be stored, **When** resume is asked, **Then** the resume fails with the storage error
   and the session is not reported as resumed.

### Edge Cases

- A stored checkpoint record written before this feature: it already has a creation time, so it is shown; nothing new
  is read from it and it replays unchanged.
- Head and checkpoint stored in the same second: reported as "same time", neither newer nor older.
- Clock moved backwards (checkpoint time earlier than the version it names): reported as older; no error.
- Legacy (non-workspace) projects: no change; the legacy recovery journal offer is untouched.
- Resume refused for other reasons (session closed, running, not the person): no checkpoint is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recovery report MUST hold the stored time of the head version and, when a checkpoint exists, the
  creation time of the latest checkpoint as two separate values.
- **FR-002**: The recovery report MUST state the draft's age relative to the saved score as one of newer, older or same
  time, with the difference in whole seconds.
- **FR-003**: When no checkpoint exists the report MUST hold no draft time and no age (the old route), and the scan
  result is otherwise unchanged.
- **FR-004**: The recovery report MUST list every draft key of the latest checkpoint (the items a recover restores)
  with the id and creation time of the checkpoint it came from.
- **FR-005**: The person's resume of a paused or pausing session MUST write a checkpoint of reason stage on the
  session's branch in the same resume, after the session is marked resumed and its interrupted tasks are requeued and
  before the resume is recorded as done; it carries the draft text of the branch's previous latest checkpoint forward
  (none when there was none), so no draft is lost, and it becomes the branch's latest checkpoint.
- **FR-006**: A failed post-resume checkpoint MUST make the resume report the storage error; no resume is reported as
  done without its checkpoint. The session status and requeued tasks MG-370 already wrote stay as they are; the next
  recovery scan classifies them from durable markers as before, and nothing is sent.
- **FR-007**: Refused resumes (read-only, closed, running, not the person) MUST write no checkpoint.
- **FR-008**: Stored workspaces, checkpoints and sessions written before this feature MUST read and replay unchanged;
  no stored field is added or rewritten.
- **FR-009**: Tests MUST make no provider call and spend nothing; each acceptance test MUST fail on a planted run with
  MG-343's passed behaviour (no draft time, no per-item time, no post-resume checkpoint).
- **FR-011**: The recovery report MUST carry draft keys and times only, never draft text, file paths or credentials.
- **FR-010**: The studio display of the two times and the per-item times (src/gui) is a split for the studio window
  slot; this feature delivers the Qt-free report values the display reads.

### Key Entities

- **Recovery report**: the startup recovery scan result; gains the head time, the draft checkpoint time and the age.
- **Restored item**: one draft key restored from a checkpoint, with the checkpoint id and time.
- **Post-resume checkpoint**: a stage checkpoint written by the person's resume.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of recovery scans with a checkpoint, the report shows the draft time and the saved-score time
  separately and the age class matches a direct comparison of the two stored times.
- **SC-002**: Every restored item (100%) names the checkpoint time it came from.
- **SC-003**: After every successful resume, the latest checkpoint of the branch is later than or equal to the resume
  and newer than the pause checkpoint.
- **SC-004**: All three acceptance tests fail on the planted MG-343-as-passed run and pass on the feature.
- **SC-005**: Existing checkpoint, recovery and pause/resume tests pass unchanged.

## Assumptions

- Times are the stored UTC creation times already on version and checkpoint records; no new clock is introduced.
- "Item" means a draft key of the checkpoint bundle (MGL source, composer session record, studio view).
- The post-resume checkpoint carries the previous latest checkpoint's draft text forward unchanged (FR-005); it adds no
  draft of its own.
- Display wording in the studio is decided by the studio window split.

## Notes

- Proposed splits: the src/gui display of the two times and per-item times goes to the studio window slot as a split
  (MG-2454 GUI part). The Qt-free part fits well under 3 hours.
