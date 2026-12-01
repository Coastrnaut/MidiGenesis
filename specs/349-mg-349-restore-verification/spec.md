# Feature Specification: MG-349 Restore verification

**Feature Branch**: `worktree-agent-a9d39b3f4f9744adb` (spec directory `349-mg-349-restore-verification`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-349 Restore verification: Verify integrity, hashes, schema and referenced blobs before opening backup. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Restore into new workspace; corrupt backup rejected, original unchanged. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 item 5 ("Recovery browser offers inspect, resume, restore as new workspace,
export; no destructive default"; "never overwrite original"; backups "verify hashes and integrity"). Builds on MG-347
(backup folder, manifest, `verifyBackupFolder`) and MG-348 (backup list and status).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: What does "every stored version decodes with the content it refers to" check? → A: For every version id in the
  copy, the version envelope blob is read and decoded, which requires every blob it references (score, plan,
  constraints, locks) to exist and hash-verify; one failure refuses the restore (`ws.restore.content`).
- Q: How is "original unchanged" demonstrated? → A: The original workspace stays open in the test with its own store;
  its database file hash (after a fold of its journal before the measurement), version list, heads and event count are
  compared before and after the restore, and the backup folder's file hashes too.
- Q: Does the restored workspace get a new identity? → A: No: it keeps the workspace id (same song history); a
  `workspace.restored` event records the backup id and its creation time, so the history shows where it came from.
- Q: Which folder does the studio propose for the restore? → A: None automatically: the person chooses the backup from
  the backup folder and types a new folder; an existing folder is refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Restore a backup as a new song workspace (Priority: P1)

The musician picks a backup and a new folder. The studio checks the backup completely before anything is opened -
file hash, engine integrity, schema version, the manifest's description and every stored version with all the content
it refers to - and only then creates a new song workspace from it. The original song is not touched.

**Why this priority**: Restoring is the reason backups exist; restoring into a new place keeps the original safe.

**Independent Test**: Back up a song, restore it into a new folder, compare every version (ids and content) with the
original, and compare the original's files before and after.

**Acceptance Scenarios**:

1. **Given** a verified backup and a folder that does not exist, **When** restored, **Then** a new song workspace exists
   there with every version of the backup, the same branch heads, and a restore record naming the backup.
2. **Given** the original song is open while restoring, **When** the restore finishes, **Then** the original's stored
   versions, heads and events are unchanged.

---

### User Story 2 - A damaged or altered backup is refused (Priority: P1)

If the backup file was changed, truncated or tampered with, or a version's content is missing, the restore is refused
with a plain reason before any new workspace appears.

**Independent Test**: Corrupt backups in several ways (bytes flipped, truncated, manifest altered, a version's content
removed with the manifest rewritten to match, a newer schema); each restore is refused with its reason; no target
folder exists afterwards; the original is unchanged.

**Acceptance Scenarios**:

1. **Given** a backup whose file hash differs, **When** restored, **Then** refused (`ws.backup.hash`).
2. **Given** a version whose stored content is missing (manifest rewritten to match), **When** restored, **Then**
   refused (`ws.restore.content`) even though the hash and manifest agree.
3. **Given** a backup written by a newer schema, **When** restored, **Then** refused (`ws.restore.schema`).
4. **Given** a target that already exists, **When** restored, **Then** refused (`ws.restore.exists`); nothing is
   overwritten.

---

### User Story 3 - I can check a backup without restoring it (Priority: P2)

The musician can verify a backup (same checks) and see the number of versions checked, without creating anything.

**Acceptance Scenarios**:

1. **Given** a backup, **When** verified, **Then** the result reports versions checked and the backup is not changed.

### Edge Cases

- The target's parent folder does not exist: created; the target itself must not exist.
- A restore that fails after copying leaves no target folder and no staging folder.
- An older schema version backup: the restored copy is upgraded by the normal migrations in the new workspace only.
- The backup folder holds extra files or links: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a backup is opened for restore, the system MUST verify: the folder holds exactly the copy and the
  manifest; the copy's SHA-256 and size equal the manifest; the engine integrity, foreign-key and blob re-hash checks
  pass; the schema version is between 1 and the version this build supports; the snapshot summary recomputed from the
  copy equals the manifest; every stored version decodes completely with all content it refers to.
- **FR-002**: Restore MUST create a new workspace folder only; an existing target is refused and never overwritten.
- **FR-003**: Restore MUST copy the verified file into a staging folder next to the target, re-check its hash, open it
  as a workspace there, record a restore event (backup id, manifest time) and publish by renaming the staging folder.
- **FR-004**: On any failure the target and staging folders MUST NOT remain, and the original workspace and the backup
  MUST be unchanged.
- **FR-005**: Verification alone MUST NOT write the backup.
- **FR-006**: Errors are typed (`ws.backup.*`, `ws.restore.*`) with plain messages without absolute paths.
- **FR-008**: Verification and restore use local files only; no network access.
- **FR-007**: The studio offers File > Restore Backup as New Workspace... (choose a backup, choose a new folder), with a
  plain result message; keyboard reachable.

### Key Entities

- **RestoreReport**: manifest, target folder, versions checked, restored head.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of versions in a restored workspace equal the original's (ids and content).
- **SC-002**: 100% of the corruption cases in the test set are refused before a workspace appears.
- **SC-003**: The original workspace's stored content is byte-for-byte unchanged by restore (database file hash equal
  when no edit happened in between).

## Assumptions

- The restored workspace keeps the workspace identity of the backup (it is the same song's history); having both open
  is allowed because they are different folders with their own locks.
- Opening the restored workspace in the studio is done by the person afterwards (the result message names the folder).

## Non-goals

- Archive import (MG-354), merging a backup into an existing workspace, restoring over the original.
