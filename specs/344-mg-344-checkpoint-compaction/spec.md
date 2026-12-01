# Feature Specification: MG-344 Checkpoint compaction

**Feature Branch**: `worktree-agent-a4960a0418cee0193` (spec directory `344-mg-344-checkpoint-compaction`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-344 Checkpoint compaction: Use bounded WAL/checkpoint policy, journal size monitoring and safe maintenance. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No history deletion; busy readers do not block GUI or cause false saved status. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 item 5 ("SQLite local filesystem WAL + synchronous FULL ... handle busy, disk
full ...; keep WAL maintenance off UI thread; do not promise hardware-level zero loss") and the history rules
("no history rewriting", "no silent deletion of unique history"). Builds on MG-323 (SQLite adapter), MG-324 (single
writer, thread-owned connections), MG-326 (readers hold snapshots), MG-337 (verified WAL + synchronous FULL, save
status) and MG-342/MG-343 (autosave and periodic checkpoints keep writing small transactions).

Terminology: in this feature "journal" is the database's write-ahead log file next to the song workspace database;
"journal checkpoint" is the engine operation that copies committed pages from that log back into the database file.
It is different from the MG-343 draft checkpoints (rows recording drafts), which are never deleted.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: Does maintenance ever delete MG-343 draft checkpoint rows to "compact" them? → A: No. Draft checkpoints are history
  of the person's drafts; this feature only folds the journal. Retention of old draft checkpoints is out of scope.
- Q: Which connection runs maintenance in the studio? → A: A separate connection opened on the maintenance worker's own
  thread; the studio's connection and the single writer are never used for it.
- Q: When is the reset (truncate) fold allowed to wait? → A: Only on the maintenance worker, bounded by the busy
  timeout; a timeout is reported as deferred. The non-blocking fold never waits.
- Q: How is "history not deleted" demonstrated? → A: Count versions, branches, checkpoints, events and candidates and
  hash every stored version before and after maintenance with an independent read; both must be equal.
- Q: Does a read-only second instance run maintenance? → A: No; it only reads (reported as not applicable).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The workspace does not grow without bound while I work (Priority: P1)

A musician edits for hours; every edit and draft checkpoint is a small committed transaction. The write-ahead journal
next to the song database is folded back into the database regularly, so it stays within a bounded size instead of
growing for the whole session.

**Why this priority**: An ever-growing journal wastes disk, slows reopen and recovery, and can lead to disk-full
failures.

**Independent Test**: Write many versions to a real workspace with a journal threshold of a few hundred KB; run
maintenance; check the journal shrank (or was reset) and every version is still present and readable.

**Acceptance Scenarios**:

1. **Given** a journal above the maintenance threshold and no readers, **When** maintenance runs, **Then** all
   committed pages are copied back and the journal is reset or bounded, and the number of versions, checkpoints and
   events is unchanged.
2. **Given** a journal below the threshold, **When** maintenance runs, **Then** nothing is done.

---

### User Story 2 - Background readers never freeze the studio or fake "saved" (Priority: P1)

Other parts of the studio (read models, exports, a second read-only window) may be reading an older snapshot while
maintenance runs. Maintenance never waits on the studio's thread, never blocks edits, and never changes the save badge:
when readers prevent copying some pages, maintenance reports "deferred" and tries again later.

**Why this priority**: The acceptance names exactly this: busy readers must not block the GUI or cause a false saved
status.

**Independent Test**: Hold a reader snapshot open, write more versions, run maintenance from a background worker:
the request returns at once, maintenance reports deferred, the save status is unchanged, edits keep committing, and
after the reader closes the next run completes.

**Acceptance Scenarios**:

1. **Given** a reader holding an old snapshot, **When** maintenance runs, **Then** it reports deferred (not an error),
   the save status is unchanged and the reader still sees its snapshot.
2. **Given** maintenance in progress, **When** the musician completes an edit, **Then** the edit is committed without
   waiting for maintenance to finish.
3. **Given** the reader closed, **When** maintenance runs again, **Then** it completes.

---

### User Story 3 - I am warned when the journal stays large (Priority: P2)

If the journal stays above a warning size (for example because a long-running reader keeps it from shrinking), the
studio reports it in plain words so the musician can close the other reader or reopen the workspace.

**Why this priority**: Silent growth is the failure mode; a warning makes it actionable.

**Independent Test**: Force the journal above the warning size with a reader held open; check the warning flag and
message.

**Acceptance Scenarios**:

1. **Given** a journal at or above the warning size after maintenance, **When** the report is read, **Then** it says
   the journal is large and why, without claiming any data is lost.

### Edge Cases

- Rollback-journal (fallback) or read-only workspaces (including a second read-only instance): no journal maintenance
  (reported as not applicable).
- Maintenance requested while a previous request is still queued: the queued one is reused (no pile-up).
- Engine busy past its timeout during the reset mode: reported as deferred, retried later.
- Storage error during maintenance: reported as an error of maintenance only; it never marks edits failed or saved.
- Database closed or worker stopped: requests are refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Maintenance MUST only fold the journal back into the database (engine checkpoint); it MUST NOT delete,
  vacuum or rewrite any versions, branches, checkpoints, events, candidates, decisions or other rows.
- **FR-002**: A pure policy MUST decide the action from the measured journal size: none below a passive threshold
  (default 4 MiB); a non-blocking fold from there; a reset fold (truncate the journal file) only at or above a reset
  threshold (default 64 MiB); at most once per minimum interval (default 30 s); thresholds validated
  (0 < passive <= reset <= warning; interval 1 s..1 h).
- **FR-003**: Maintenance MUST run on its own worker and connection; requesting it MUST return immediately; at most one
  request is queued at a time.
- **FR-004**: When readers or a writer prevent folding all pages, the result MUST be "deferred" (not an error); busy
  timeouts are deferred too.
- **FR-005**: Maintenance MUST NOT change the save status (no saved, no failed).
- **FR-006**: The workspace MUST cap the journal file size kept after a reset at 64 MiB (engine journal size limit),
  verified when the workspace is opened.
- **FR-007**: A report MUST give the journal size before and after, the action, the pages in the log and folded, the
  deferred flag and a "journal large" warning at or above the warning size (default 256 MiB).
- **FR-008**: The studio MUST request maintenance periodically (about every 30 s) while a writable workspace is open,
  and show the "journal large" warning in the status bar.

### Non-functional Requirements

- **NFR-001**: The studio thread never waits for maintenance (requesting is constant time).
- **NFR-002**: Qt-free policy and worker in the core; storage adapter implements the engine operations; no network.
- **NFR-003**: Process-level evidence only; no power-cut claim.
- **NFR-004**: No new control: the warning is a status-bar message (read by screen readers with the status bar); reports
  carry sizes and counts only, never file paths or personal data.

### Key Entities

- **Journal status**: supported, journal mode, journal size, size limit, auto-fold page threshold.
- **Maintenance report**: before status, action (none/passive/reset), pages in log / folded, deferred, journal large,
  size after.
- **Journal policy**: passive threshold, reset threshold, warning size, minimum interval.

## Non-goals

- Deleting or merging draft checkpoints, history, rejected candidates or any rows (retention is a separate feature).
- VACUUM / file shrinking of the main database.
- Backups (MG-347..MG-349).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After maintenance with no readers, the journal is at most the size limit and every version stored before
  is still readable (100% of versions, events and checkpoints counted equal).
- **SC-002**: With a reader holding a snapshot, maintenance reports deferred, the save status is unchanged, and a
  request returns to the caller in under 50 ms.
- **SC-003**: An edit committed while maintenance runs completes without error.
- **SC-004**: The warning appears whenever the journal remains at or above the warning size after maintenance.

## Assumptions

- Thresholds as above are defaults for a local desktop workspace; the test uses small thresholds.
- The engine's own automatic fold (default 1000 pages) stays enabled; this feature adds bounded, observable maintenance
  on a separate connection.
