# Feature Specification: A backup of a very long history stays readable, and no good copy is lost for it (extends MG-347, MG-348)

**Feature Branch**: `feat/mg-4084-backup-manifest` (spec folder `specs/4084-mg-4084-backup-manifest-too-large`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4084, research's reading in MidiGenesis-tmp/research-r/JPEND/XGG.md, section "MG-4084". A backup writes its
description file (the manifest) with no size check, and every reader refuses a manifest larger than 64 MiB. With a very
long song history (about 62,000 to 67,000 versions, computed by hand from the field list) the history description inside
the manifest passes 64 MiB, so the backup cannot be read again. The scheduler only looks at readable backups for the next
due time, so the window's check every 60 seconds makes another full copy each minute, says "Last backup <now>", counts the
copy's bytes against the space limit, and the clean-up then removes the older readable scheduled backups. The song itself
is not touched; what is lost is the older safety copies, and the disk fills.

## Clarifications

### Session 2026-12-25

(Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent decision.)

- Q: Which limit decides whether a new backup keeps its history description: 64 MiB or the new 256 MiB folder limit? → A: 64 MiB, so every reader, also older programs, can read every new backup; 256 MiB is only for reading folders written earlier (FR-001, FR-009).
- Q: Does a failed manual or named backup start the one-hour wait for scheduled backups? → A: No; only a failed scheduled attempt starts it, and the person's own backups are never delayed (FR-005).
- Q: Does the one-hour wait survive a restart of the program? → A: The wait after a failure lives in the running scheduler only; after a restart the unreadable-folder rule (FR-006) still holds the schedule for a folder named within the last hour, and one attempt is allowed otherwise.
- Q: How long does the status show "history description left out: too large"? → A: For the last successful backup only; the next backup that keeps its history clears it (FR-002).
- Q: How is the manifest without history estimated before the database is copied? → A: From the live song's own summary without history (the same fields the copy's summary has), with the copy's hash and size written at their full width; the real manifest is checked again after the copy (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song with a very long history still gets a readable backup (Priority: P1)

The person works on a song with a very long history. A backup is made (scheduled, manual or named). Its full history
description would make the manifest larger than readers accept, so the backup is written without that optional part and
says so in plain words: "history description left out: too large". The backup is listed, verifies and restores like any
other backup.

**Why this priority**: today such a backup is written but can never be read, which starts the loss in Story 2.

**Independent Test**: with a test manifest limit of 20 kB and a song of 100 versions, a backup is made; it is written
without the history description, says so, is listed, verifies and restores. The planted build without the size check
writes the full description and the backup is refused at its read-back.

**Acceptance Scenarios**:

1. **Given** a song whose manifest with the history description is larger than the limit and without it smaller,
   **When** a backup is made, **Then** the manifest has no history description, the result says "history description
   left out: too large", and the backup is listed with its manifest, verifies and restores every version.
2. **Given** a song whose manifest is too large even without the history description, **When** a backup is made,
   **Then** it is refused with `ws.backup.manifest` before the database is copied, and no folder (published or staging)
   is left in the backup location.
3. **Given** any backup being made, **When** its manifest is written into the staging folder, **Then** it is read back
   from the staging folder by the same reading step that restore uses, and the backup is published only when that read
   gives back the same manifest.

---

### User Story 2 - An unreadable or failed backup never costs a good copy (Priority: P1)

A backup location holds a scheduled backup that cannot be read (for example one written by an older program with a
manifest too large), or making the scheduled backup fails. The scheduler does not try again at every 60-second check:
the next try is one hour later at the earliest. Unreadable folders are never removed, the status names them with their
size, and their bytes never cause a readable backup to be removed for the space limit.

**Why this priority**: this is the actual loss: older good copies deleted, a full copy made every minute, the disk filling.

**Independent Test**: (a) with an unreadable backup folder in the location and a scheduled backup that fails, ten checks
one minute apart make at most one attempt (the planted due time of today makes ten). (b) With two readable scheduled
backups and one large unreadable folder whose bytes put the total over the space limit, the clean-up plan keeps both
readable backups (the planted sum of today removes the older one).

**Acceptance Scenarios**:

1. **Given** a scheduled backup that failed at time T, **When** the scheduler is checked at T + 1 minute .. T + 59 minutes,
   **Then** no new attempt is made; the next due time shown is T + 1 hour or later.
2. **Given** an unreadable folder named like a backup made at time T and no readable scheduled backup after T, **When**
   the scheduler is checked before T + 1 hour, **Then** no new backup is attempted.
3. **Given** two readable scheduled backups and one unreadable folder, together over the space limit while the two
   readable ones alone are under it, **When** the clean-up runs, **Then** both readable backups and the unreadable folder
   stay.
4. **Given** unreadable folders in the location, **When** the status is shown, **Then** it names their count and their
   size ("N unreadable backup folder(s) (S MB) are kept untouched").

---

### User Story 3 - A backup written earlier with a 64 to 256 MiB manifest can be used again (Priority: P2)

Backups already written by earlier programs on this computer may have a manifest between 64 and 256 MiB. They can be
listed, verified and restored: the file size limit and the JSON reading limit for backup folders are raised together to
256 MiB. A portable archive keeps its 64 MiB limit for the backup manifest inside it. Every check (file hash, integrity,
versions) still runs.

**Why this priority**: it brings back the copies that are already unreadable; new backups (Story 1) no longer pass 64 MiB.

**Independent Test**: a valid backup whose manifest is padded with whitespace to between 64 and 256 MiB is listed,
verified and checked for restore. The planted build that raises only the file limit (the JSON limit stays 64 MiB) refuses
it.

**Acceptance Scenarios**:

1. **Given** a backup folder whose manifest is 70 MiB of valid content, **When** it is listed, verified and checked for
   restore, **Then** all three succeed with every check run.
2. **Given** a portable archive, **When** it is imported, **Then** its backup manifest entry keeps the 64 MiB cap of
   today (`ws.archive.limit`); this code path is unchanged and stays covered by the existing archive import tests.
3. **Given** a manifest larger than 256 MiB in a backup folder, **When** it is read, **Then** it is refused with
   `ws.backup.manifest` ("the backup manifest is too large").

---

### User Story 4 - An interrupted or out-of-space backup leaves nothing that looks like a backup (Priority: P3)

**Why this priority**: the read-back of Story 1 adds a step inside the staging folder; it must keep today's guarantees.

**Independent Test**: a folder left by a kill during the copy (a `.staging-` folder with a partial copy) is never listed;
a backup whose copy cannot be written (full disk, injected) is refused and its staging folder removed.

**Acceptance Scenarios**:

1. **Given** a `.staging-<name>` folder with a partial copy in the backup location, **When** backups are listed, **Then**
   it is not listed, and the scheduler's counts do not include it.
2. **Given** a store whose snapshot write fails with a full-disk error, **When** a backup is made, **Then** it is refused
   with that store error and no staging or published folder is left.

### Edge Cases

- The manifest with history is exactly at the limit: it is kept with history (the limit is inclusive, as readers accept
  sizes up to and including the limit).
- An unreadable folder whose name is not a backup name (no time in it): it never delays the schedule, but it is still
  never removed and its size is still named.
- A later successful backup clears the one-hour wait at once; the next due time is again interval-based.
- A folder or a readable backup is dated ahead of the clock (the clock was wrong once, or is wrong now): it doesn't hold
  the schedule. This replaces MG-348's edge case "the clock goes backwards: no extra backup": one extra backup is made.
- Manual and named backups made by the person are not delayed by the wait; only the schedule is.
- Older programs reading a new backup without history: they verify it as before (the history part is optional).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A backup MUST be written with the history description only when the whole manifest stays within the
  written-manifest limit (64 MiB, the size every reader, also older ones, accepts); otherwise it MUST be written without
  the history description.
- **FR-002**: When the history description is left out, the backup result MUST say so with the text "history description
  left out: too large"; the command line's backup output and the scheduler's status sentence MUST show it, the status
  for the last successful backup only (a later backup with history clears it).
- **FR-003**: Before the database is copied, the backup MUST estimate the manifest without the history description from
  the live song; when that is already over the limit, it MUST refuse with `ws.backup.manifest` ("the backup manifest is
  too large even without the history description") and create no folder. After the copy, a manifest still over the
  limit MUST be refused the same way and its staging folder removed.
- **FR-004**: A backup MUST count as made only after its manifest was read back from the staging folder by the same
  reading step that listing, verification and restore use, with the same limit, and the read manifest equals the written
  one; otherwise it MUST be refused and the staging folder removed.
- **FR-005**: After a failed scheduled backup at time T, the scheduler MUST NOT attempt another scheduled backup before
  T + 1 hour; a later success clears this. Failed manual or named backups do not start this wait, and the wait never
  delays the person's own backups. The wait lives in the running scheduler; after a restart FR-006 still applies.
- **FR-006**: An unreadable folder whose name carries a backup time T MUST hold the next scheduled attempt until T + 1 hour
  at the earliest when no readable scheduled backup is newer than T.
  A folder dated ahead of the clock holds nothing (FR-013).
- **FR-013**: A date ahead of the clock MUST NOT count as recent: neither an unreadable folder nor a readable scheduled
  backup with such a date may hold the next scheduled backup, nor may a wait from a failed attempt that is longer than
  1 hour from now. The clean-up MUST treat such backups as older than all others, so that it never removes the backup
  just made in favour of one of them; the rule that no version is lost stays. The status names the newest backup that is
  not dated ahead, when there is one.
- **FR-007**: The clean-up MUST never remove an unreadable folder, and the space-limit rule MUST count only readable
  backups' bytes when deciding to remove a readable backup.
- **FR-008**: The status MUST name unreadable folders with their count and total size ("N unreadable backup folder(s)
  (S MB) are kept untouched."). The status's total space used still counts every folder, readable or not; only the
  space rule's decision to remove (FR-007) counts readable backups alone.
- **FR-009**: Reading a backup folder's manifest MUST accept up to 256 MiB, with the file size limit and the JSON reading
  limits (bytes, and the element count by the same factor) raised together; the portable archive's backup manifest
  entry MUST keep its 64 MiB limit.
- **FR-010**: Every existing verification check (exact files, file hash and size, integrity report, recomputed summary,
  branch heads, version decoding at restore) MUST stay unchanged.
- **FR-011**: A smaller manifest limit MUST be settable for tests only (default the written-manifest limit), used by both
  the write decision and the read-back; a test-only step fault (default none) may fail a backup at a named step. With the
  defaults, product behaviour is as FR-001..FR-010 say.
- **FR-012**: No new message carries an absolute path (as the backup messages today, backup.h).

### Key Entities

- **Backup manifest**: the description file of a backup folder; its history description part is optional.
- **Written-manifest limit**: 64 MiB, the largest manifest a backup writes.
- **Folder reading limit**: 256 MiB, the largest manifest read from a backup folder on this computer.
- **Retry wait**: one hour after a failed or unreadable scheduled backup.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a 20 kB test limit and 100 versions, 1 of 1 backups is written without the history description, says
  so, and is listed, verified and restored with all 100 versions; the planted build without the check fails.
- **SC-002**: With a test limit too small even without history, the backup is refused with `ws.backup.manifest` and the
  backup location holds 0 folders afterwards.
- **SC-003**: Ten scheduled checks one minute apart after a failure make at most 1 attempt (planted: 10).
- **SC-004**: Two readable backups and one large unreadable folder over the space limit: 2 of 2 readable backups stay
  (planted: 1).
- **SC-005**: A 70 MiB valid backup manifest is listed, verified and checked for restore: 3 of 3 succeed; with only the
  file limit raised it is refused (planted).
- **SC-006**: A partial `.staging-` folder is listed 0 times; a full-disk backup leaves 0 folders.
- **SC-007**: Each of SC-001..SC-006 has a plant that turns its test red; the plants and their red logs are kept in
  MidiGenesis-tmp/spec-handover/mg-4084/, and every plant is reverted. Tests are named `backlog.mg4084.<case>`.

## Assumptions

- Research's size model (about 1 kB per version with the history description, about 50 bytes without) is computed, not
  measured on a real song; tests use a small test limit instead of 60,000 versions.
- The whitespace-padded manifest stands in for a real 64-256 MiB manifest written by an earlier program: readers parse
  the content, not the bytes, so the size limits are what is tested.
- The full-disk case is injected through the store's snapshot step (a test store whose snapshot fails with the
  storage layer's full-disk code); no real disk is filled.
- The GUI keeps calling the scheduler every 60 seconds; the wait lives in the scheduler, so no GUI change is needed.
- Out of scope: making the history description itself smaller, and backups larger than 256 MiB from earlier programs.
