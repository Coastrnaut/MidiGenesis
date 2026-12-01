# Feature Specification: MG-348 Backup scheduling

**Feature Branch**: `worktree-agent-a9d39b3f4f9744adb` (spec directory `348-mg-348-backup-scheduling`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-348 Backup scheduling: Create rotating daily/local checkpoints and manual named backup with user quota. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No pruning of unique revisions; backup status and failed write visible. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 item 5 ("User-selected rotating backups plus named versions; no silent
deletion of unique history"; "Save failures are sticky and actionable"). Builds on MG-347 (verified snapshot backups,
manifest with the list of version ids, listing). Precedes MG-349 (restore).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: How is "no pruning of unique revisions" demonstrated when the live history never deletes versions? → A: The rotation
  takes the set of version ids that count as "present elsewhere" from the live song plus the kept backups; tests build a
  backup whose manifest lists a version id the live song does not have (as a restored or pruned history would) and show
  it is never removed, while rotation still removes the other old scheduled backups.
- Q: How often does the studio check whether a backup is due? → A: At song open and then once per minute (a timer); the
  backup itself is created only when due (interval elapsed since the newest scheduled backup), at most one per check.
- Q: When does a failed write stop being shown? → A: Only after a later backup (scheduled, manual or named) succeeds;
  closing the dialog does not clear it. The failure is not written into the song (backups never write the live song).
- Q: Where do the settings live and what is the default? → A: Per user on this computer (application settings): enabled
  yes, interval 24 h, keep 7, quota 1 GiB, location `<workspace>/backups`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My song is backed up every day without my thinking about it (Priority: P1)

While a song is open, the studio creates a scheduled backup once per day (and at the first opportunity after a day
without one), keeps the most recent scheduled backups up to a chosen count, and removes older scheduled backups only
when every version they hold is still present in the song or in another kept backup.

**Why this priority**: Daily backups are the safety net; rotation keeps disk use bounded without losing history.

**Independent Test**: Drive the scheduler with a simulated clock over several days; check one scheduled backup per day,
rotation to the configured count, and that a backup holding a version that exists nowhere else is never removed.

**Acceptance Scenarios**:

1. **Given** a song open for 3 simulated days, **When** the scheduler runs, **Then** exactly one scheduled backup exists
   per day.
2. **Given** more scheduled backups than the configured count, **When** rotation runs, **Then** the oldest scheduled
   backups whose versions all exist elsewhere are removed and named or manual backups are never removed.
3. **Given** an old scheduled backup that holds a version present nowhere else, **When** rotation runs, **Then** it is
   kept and the status says how many backups were kept because they hold unique history.

---

### User Story 2 - I can make a named backup before a risky change (Priority: P1)

The musician chooses "Back up now" or "Create named backup..." (with a label). Named and manual backups are never
removed automatically.

**Independent Test**: Create a named backup, run rotation many times; it remains; its label is in the manifest.

**Acceptance Scenarios**:

1. **Given** a label, **When** a named backup is created, **Then** it appears in the backup list with that label and is
   never pruned.

---

### User Story 3 - I always know whether backups work (Priority: P1)

The studio shows the backup status: last successful backup time, next scheduled backup, space used against the quota,
and a failed backup write as a sticky, visible problem with its reason until a later backup succeeds.

**Independent Test**: Inject a write failure; the status shows the failure (reason, time) and keeps showing it after
further ticks until a backup succeeds; over-quota is shown when unique history cannot be pruned.

**Acceptance Scenarios**:

1. **Given** a backup write fails, **When** the status is read, **Then** it reports the failure with a plain reason, and
   the studio status bar shows it.
2. **Given** the quota is exceeded and nothing may be pruned, **When** the status is read, **Then** it says the quota is
   exceeded and that nothing was deleted.

### Edge Cases

- The backup location is unreachable or not a folder: failure status; nothing else changes.
- The clock goes backwards: no extra backup; the next due time is recomputed from the newest backup.
- An unreadable manifest in the backup folder: the folder is never pruned (its contents are unknown) and is counted.
- A read-only opener: scheduled backups still work (they do not write the live song).
- Quota smaller than one backup: the backup is still written; the status reports over-quota.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The scheduler MUST create one scheduled backup when none was created in the last interval (default 24 h,
  1..168 h) and never more than one per tick.
- **FR-002**: Rotation MUST consider only scheduled backups; manual and named backups MUST never be removed
  automatically.
- **FR-003**: A scheduled backup MAY be removed only when it is beyond the configured count (default 7, 1..365) or the
  total size is over the quota (default 1 GiB, 16 MiB..1 TiB), oldest first, AND every version id it holds is present in
  the live song or in a backup that is kept.
- **FR-004**: Backups with unreadable manifests MUST never be removed.
- **FR-005**: Status MUST report: last success (time, backup id), last failure (time, code, plain message, sticky until a
  later success), next due time, number of backups, bytes used, quota, over-quota flag, pruned ids of the last run and
  the number kept because of unique history.
- **FR-006**: Named backups take a label (1..120 bytes, no control characters); manual backups may have none.
- **FR-007**: The studio MUST offer File > Back Up Now, File > Create Named Backup..., and show the backup status (status
  bar text with an accessible name, and a status dialog), all reachable by keyboard.
- **FR-008**: The settings (location, interval, count, quota, enabled) are per user on this computer; the default
  location is `<workspace>/backups`.
- **FR-009**: Removing a backup removes only that backup folder; nothing in the live song is changed.
- **FR-010**: When removing a backup folder fails, rotation stops, the failure is shown in the status like a write
  failure, and the folder is listed again at the next run.
- **FR-011**: Status texts and messages MUST NOT contain absolute or personal paths.

### Key Entities

- **BackupPolicy**: enabled, interval, keep count, quota bytes, location.
- **BackupStatus**: the fields in FR-005.

## Success Criteria *(mandatory)*

- **SC-001**: In the simulated multi-day tests, 0 versions become unavailable (every version id of every removed backup
  is present in the song or a kept backup).
- **SC-002**: 100% of injected backup write failures are visible in the status until a later success.
- **SC-003**: Over 10 simulated days with count 3, at most 3 scheduled backups remain when all hold no unique history.

## Assumptions

- Scheduling runs while the studio has the song open (no background service); a missed day is caught up at the next tick.
- Version history in the live song is append-only today; unique-history protection matters for restored or future
  pruned histories and is still checked.
- Settings stored per user (QSettings); not in the song.

## Non-goals

- Restore (MG-349); off-site, cloud or network backups; encryption; deleting named backups from the studio.
