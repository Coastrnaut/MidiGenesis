# Feature Specification: Scheduled backups keep unpromoted edit branches, and restoring a snapshot keeps the live edit (extends MG-348)

**Feature Branch**: `feat/r7-g027-song` (no own branch; spec folder `specs/2458-mg-2458-extends-mg-348-backup-scheduling`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2458, a rule-8 addition to the passed MG-348 (Backup scheduling), source R8-185. AC-1: back up an
unpromoted edit branch (branch-backup), test `backlog.r8_185.ac01`. AC-2: restore a snapshot keeping the live edit
(revision-history), test `backlog.r8_185.ac02`. Each test must fail with the planted fault "MG-348 behaviour reverted to
its passed state". MG-348 proves rotation and status on the main song only.

## Clarifications

### Session 2026-12-22

- Q: What kind of branch is the unpromoted edit branch "idea"? → A: A draft branch the person creates from main and edits
  directly; it is never promoted or merged.
- Q: How many scheduled ticks run, how far apart, and what keep count is used? → A: Three due ticks one hour apart (t0,
  t0 + 1 h, t0 + 2 h) with the default keep count (7), so all three backups stay; one extra tick at t0 + 2 h + 1 min is
  not due and writes no backup.
- Q: The scheduler rotates after each tick, so how is the rotation of scenarios 3 and 4 made? → A: The rotation plan is
  made over the three published backups with keep count 2, so the oldest backup is the one beyond the keep count.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scheduled backups keep an unpromoted edit branch (Priority: P1)

A person works on an edit branch they have not promoted. Each scheduled backup holds that branch with its head and every
version on it. Restoring a backup brings the branch back with the same content. When rotation runs, a backup that is the
only place holding a version of that branch is kept.

**Why this priority**: an edit branch that is not promoted is still the person's work. Losing it to a backup or a
rotation would lose work without warning.

**Independent Test**: `backlog.r8_185.ac01`.

**Acceptance Scenarios**:

1. **Given** main with edits and an unpromoted edit branch "idea", **When** the scheduler runs three due ticks one hour apart (default keep
   count 7) with an edit on "idea" before each tick, **Then** each scheduled backup lists the "idea" branch with the live head of that
   moment and holds every version of the branch made so far.
2. **Given** a restore of the newest scheduled backup as a new workspace, **When** it is opened, **Then** the "idea"
   branch exists with the same head version and content as the live branch.
3. **Given** the rotation plan with keep count 2 over the three published scheduled backups, computed as if the
   first "idea" version were no longer in the live song (only the oldest backup holds it),
   **When** the rotation plan is made, **Then** that backup is not removed and is counted as kept for a unique version.
4. **Given** the same backups with that version still in the live song (the planted control), **When** the plan is made,
   **Then** the oldest backup beyond the keep count is removed, which shows that the unique-version rule keeps it in
   scenario 3.

---

### User Story 2 - Restoring a snapshot keeps the live edit (Priority: P1)

A person makes a backup, edits the song further, then restores the snapshot. A restore as a new workspace leaves the
live song and its newer edit exactly as they were. Restoring the snapshot's version inside the live song appends a new
version with the snapshot's content; the newer edit stays in the history and one undo brings it back.

**Why this priority**: a restore that overwrote the newer edit would destroy work the person was told was saved.

**Independent Test**: `backlog.r8_185.ac02`.

**Acceptance Scenarios**:

1. **Given** a backup made at snapshot S and a later acknowledged live edit E on main, **When** the backup is restored as
   a new workspace, **Then** the live main head is still E, the live song is unchanged, and the restored main head has
   S's content.
2. **Given** the same live song, **When** S's main version is restored inside the live song, **Then** exactly one new
   version is added to main, its content equals S's content, E is still in main's history, and the other branches' heads
   are unchanged.
3. **Given** that restore, **When** the person undoes once, **Then** main's content equals E's content again.

### Edge Cases

- A scheduler tick that is not yet due (t0 + 2 h + 1 min after the third tick) writes no backup.
- The rotation guard looks at version ids: a version that is in the live song or in a backup that stays keeps no old
  backup alive.
- Physical power loss during a backup is out of scope (covered by the existing crash-recovery features).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every scheduled backup MUST hold every branch of the live song, including unpromoted edit branches, each
  with the live head of that moment and every version on it.
- **FR-002**: A restored backup MUST contain each unpromoted edit branch with the same head version and content.
- **FR-003**: Rotation MUST NOT remove a scheduled backup that is the only holder of a version of an unpromoted branch
  that is no longer in the live song. When that version is still in the live song, rotation removes the oldest backup
  beyond the keep count as usual.
- **FR-004**: Restoring a backup as a new workspace MUST leave the live song unchanged, including any edit made after
  the backup.
- **FR-005**: Restoring a snapshot version inside the live song MUST append exactly one version with the snapshot's
  content to the active branch. The newer edit MUST stay in the history, and one undo MUST bring back its content.
- **FR-006**: Existing workspaces, the schema and all goldens MUST stay byte-identical. The work is test-only unless a
  real gap is found, and any gap is named in the plan.
- **FR-007**: Each acceptance test MUST fail when the MG-348 behaviour is reverted to its passed state (the planted
  fault named in the ledger).

### Key Entities

- **Unpromoted edit branch**: a branch other than main that holds the person's versions and was never promoted.
- **Scheduled backup**: a backup made by the scheduler when its interval has passed, subject to rotation.
- **Versions of a branch**: every version in the branch's history at that moment, including the versions it shares with
  main from before it was created.
- **Content identity**: the content hash of a version; two versions have the same content when their hashes are equal.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 scheduled backups hold the unpromoted branch with the right head and all
  its versions so far.
- **SC-002**: The backup that is the only holder of a version is kept (1 of 1); the planted control removes it (1 of 1).
- **SC-003**: 0 changes to the live song from a restore as a new workspace; exactly 1 new version from a restore inside
  the live song, and the newer edit's content is back after one undo.
- **SC-004**: 0 changed bytes in existing goldens, fixtures and the schema.

## Assumptions

- "Only the oldest backup holds it" is expressed through the rotation planner's input: the version is left out of the
  live versions and out of the newer backups' version lists (every later backup also holds earlier versions). The live
  song is not edited to remove a version, because this feature does not cover discarding branches.
- Scheduler times are given by the test; the scheduler has no timer of its own.
- The tests run offline with no provider.
- MG-348 (pass) is the only predecessor.
