# Feature Specification: MG-347 Backup creation

**Feature Branch**: `worktree-agent-a9d39b3f4f9744adb` (spec directory `347-mg-347-backup-creation`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-347 Backup creation: Use SQLite online backup or consistent snapshot, not copy live DB alone. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Restore verified backup while active WAL exists; manifest matches snapshot. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 item 5 ("Backups use online backup/consistent snapshot, verify hashes and
integrity, never copy only live DB"; "excludes keys and raw transcripts by default"); ADR docs/round3/adr/0001-workspace.md
"Durability and backup" (decision B: the database engine is reached through the Qt SQL driver, which offers no
incremental backup interface, so a backup is a consistent snapshot copy written by the engine itself into a new file,
then verified). Builds on MG-319 (schema), MG-321 (content-addressed blobs), MG-323 (adapter, integrity report),
MG-337 (durability settings) and MG-344 (journal maintenance). Precedes MG-348 (scheduling and quota) and MG-349
(restore verification and restore as a new workspace).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: How is "restore while an active write-ahead journal exists" demonstrated? → A: A real workspace file is written
  with journal maintenance disabled for the test, so committed versions remain only in the write-ahead journal (journal
  size > 0, file change observable); while a second reader connection holds a snapshot open, the backup is created,
  copied to a new folder and opened there as a separate workspace; every live version (by id) must decode equal.
- Q: What does "manifest matches snapshot" compare? → A: The manifest stored next to the copy is compared field by field
  with a manifest recomputed from the copy (file hash and size, identity, schema version, heads, version ids, blob
  digest and counts); any difference rejects the backup (`ws.backup.mismatch`).
- Q: Where are backups written by default, and is the folder name meaningful? → A: `<workspace>/backups/`; one folder
  per backup named `<UTC yyyymmddThhmmssmmmZ>-<8 hex>`; the label lives in the manifest only (no user text in paths).
- Q: Does a read-only opener's backup write anything into the live workspace? → A: No. Backup creation writes no event
  or record into the live database (the backup list is read from the backup folder); MG-348 adds visible status.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Back up my song while I keep working (Priority: P1)

The musician asks for a backup of the open song. The studio writes a complete, self-contained copy of the song's
history as it was at one instant, even while recent changes still sit in the write-ahead journal and other readers are
open, checks the copy, and records what the copy contains in a manifest next to it.

**Why this priority**: A backup that misses recent work or is internally inconsistent is worse than none; this is the
basis of every later backup, restore and archive feature.

**Independent Test**: Open a workspace, store several versions so committed changes are still in the write-ahead
journal (not folded into the main file), create a backup, open the backup as a separate workspace and compare its
branch heads, versions and blobs with the live workspace at backup time; compare the manifest with the backup.

**Acceptance Scenarios**:

1. **Given** a workspace with committed versions still in the write-ahead journal, **When** a backup is created,
   **Then** the backup contains every committed version (same branch heads, same version identifiers, same blobs).
2. **Given** a finished backup, **When** its manifest is compared with the backup copy, **Then** the file hash and size,
   workspace identity, schema version, branch heads, version list, blob digest and record counts all match.
3. **Given** a finished backup, **When** it is restored (opened as a copy in a new location), **Then** every stored
   version decodes and equals the live version with the same identifier.

---

### User Story 2 - A backup is never half-written or misleading (Priority: P1)

If anything fails while the backup is written or checked (no space, no permission, the copy fails its integrity check),
the musician sees a plain failure and no backup is listed; the live song is unchanged.

**Why this priority**: A partially written backup that looks complete would defeat restore.

**Independent Test**: Inject failures at the copy, verification and manifest steps; check that no published backup
directory exists, the staging directory is removed, the live database is byte-for-byte untouched in its content (same
versions, same heads) and the error code names the cause.

**Acceptance Scenarios**:

1. **Given** the copy step fails, **When** a backup is requested, **Then** the request fails with a typed error and no
   backup appears in the backup list.
2. **Given** the copy fails verification (integrity, foreign keys, blob hashes or manifest mismatch), **When** a backup
   is requested, **Then** it is rejected and removed; nothing is published.
3. **Given** the target name already exists, **When** a backup is requested, **Then** nothing is overwritten.

---

### User Story 3 - My backups never carry secrets or raw transcripts (Priority: P2)

The backup contains only the song database: no provider keys (never stored in the workspace) and no encrypted transcripts
(MG-491 rows are scrubbed from the copy by default, as MG-492 excludes them from exports).

**Independent Test**: Create a workspace with a stored (test-scheme) transcript row and transcript settings, plus a stray
file in the workspace folder; back up; the copy holds no transcript rows or settings and the backup folder holds only
the copy and the manifest; the live workspace keeps its transcript.

**Acceptance Scenarios**:

1. **Given** stored transcripts and other files in the workspace folder, **When** a backup is created, **Then** the
   backup holds only the database copy (without transcript rows) and the manifest.
2. **Given** the person explicitly asks to include transcripts, **When** a backup is created, **Then** the rows are kept.

---

### Edge Cases

- A read-only opener (second instance) may create a backup: the snapshot does not write to the live workspace.
- A write transaction is open on the same connection: the backup is refused with a busy error (nothing written).
- The backup root does not exist: it is created; a root that is a file is refused.
- Two backups within the same millisecond: names are unique (time plus random identifier); never overwritten.
- A store that cannot snapshot (the in-memory test store): typed not-supported error.
- Large workspace: hashing reads the copy in bounded chunks.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A backup MUST be produced by the database engine as a consistent snapshot written to a new file (never by
  copying the live database file or its journal files).
- **FR-002**: The snapshot MUST include every committed transaction, including changes not yet folded from the
  write-ahead journal into the main file.
- **FR-003**: The copy MUST be verified before it is published: engine integrity check, foreign-key check, re-hash of
  every content blob, a readable schema version and a successful read of every branch head.
- **FR-004**: A manifest (schema `mg.backup/1`) MUST record: backup id, creation time (UTC), reason (manual, scheduled,
  named), optional label, workspace identity, schema version, file name, file SHA-256 and size, branch names with ids
  and heads, the sorted list of version identifiers, the blob count and a digest over the sorted blob hashes, and record
  counts (versions, blobs, events, candidates). The manifest MUST be derived from the verified copy, so it describes
  exactly the snapshot.
- **FR-005**: Publishing MUST be all-or-nothing: the backup is written into a staging directory and becomes visible only
  by renaming the complete directory; on any failure the staging directory is removed and nothing is published.
- **FR-006**: An existing backup directory or file MUST never be overwritten.
- **FR-007**: A backup MUST contain only the database copy and the manifest; the copy MUST NOT hold transcript rows or
  transcript settings unless explicitly requested (no keys, lock files or other
  workspace files).
- **FR-008**: Errors MUST be typed (`ws.backup.*`, `ws.store.*`) with plain messages that contain no personal paths.
- **FR-009**: Backup creation MUST NOT change the live workspace's versions, heads, events or save status.
- **FR-010**: The core logic (staging, verification orchestration, manifest) MUST stay free of Qt and network; the
  engine-specific snapshot and integrity report are provided through the storage port.
- **FR-011**: Listing backups MUST read manifests only from published directories and report unreadable ones as
  invalid rather than skipping them silently.
- **FR-012**: Backup folders MUST be named `<UTC yyyymmddThhmmssmmmZ>-<8 lowercase hex>`; user labels never appear in
  paths. A manifest that differs from the one recomputed from its copy MUST be rejected (`ws.backup.mismatch`).

### Key Entities

- **Backup**: a published directory under the backup root holding `backup.sqlite` (the snapshot) and `manifest.json`.
- **Backup manifest**: the description above; JSON, canonical key order.
- **Snapshot summary**: the manifest's content part computed from any store reader (heads, versions, blobs, counts).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the tested cases, 100% of committed versions present in the live workspace at backup time (including
  those only in the write-ahead journal) are present in the backup.
- **SC-002**: For every created backup, the manifest recomputed from the backup equals the stored manifest (0 field
  differences).
- **SC-003**: In every injected-failure case, 0 backups are published and 0 staging directories remain.
- **SC-004**: A backup of a workspace with 100 versions completes and verifies in under 10 seconds on the development
  host (measured, reported).

## Assumptions

- Default backup root: `<workspace>/backups/`; any other local folder may be passed (MG-348 adds user choice and quota).
- Snapshot through the engine's "copy into a new file" statement (ADR decision B); the incremental backup interface is
  not reachable through the Qt SQL driver.
- The restored copy keeps the original workspace identity (it is the same song's history); restore as a new workspace
  with checks before opening is MG-349.
- Scheduling, rotation and quota are MG-348; restore browser and full restore verification are MG-349.

## Non-goals

- Portable archive export/import (MG-353/MG-354), transcript export (MG-355), scheduling (MG-348).
- Encryption of backups; remote or cloud backup; any network access.
