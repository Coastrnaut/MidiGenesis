# Feature Specification: Backup and restore prove the restored song is the same song (extends MG-347)

**Feature Branch**: `feat/r7-g027-song` (no own branch; spec folder `specs/2457-mg-2457-extends-mg-347-backup-creation`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2457, a rule-8 addition to the passed MG-347 (Backup creation), source R8-184. The MG-347 tests check
that a backup is a verified, consistent snapshot. They do not check that the restored song is the same song in every
part a person relies on: what the stored assistant suggestions contain, the named snapshot, the content of each track,
and what happens when a backup is asked for while an edit is still being written.

## Scope

This feature covers acceptance items AC-3, AC-4 and AC-5 of MG-2457. It uses the existing backup (MG-347), restore
(MG-349) and named version (MG-380) behaviour on real workspace files.

The other ledger items are proposed as a split and stay open. They are not part of this feature:

- **AC-1** (audition a system MIDI output device) needs a real output device and a person listening.
- **AC-2** (the start screen recognises a restored workspace) is a change to the studio start screen.
- **AC-6** (scheduled backups with safe rotation and a Backup Status view) belongs to backup scheduling (MG-348 and its
  addition MG-2458).

## Clarifications

### Session 2026-12-22

- Q: How is the planted changed suggestion made, given that a restore never writes the backup or the original? → A: As a
  twin workspace built the same way with the same fixed ids and times, except that one suggestion's stored content
  differs. Its versions, heads and counts equal the original's, and its restore is compared with the original.
- Q: How is the planted changed note made for the track digest? → A: The same way: a twin workspace whose last version on
  main differs from the original in one note's velocity only. Counts of versions, tracks and notes stay equal, and the
  digest must name that track.
- Q: Which acknowledged edits does the busy and exact-head check use? → A: Three edits on main and one on the alternative.
  A backup is made after each acknowledgement, and each backup must hold that moment's durable heads and every version
  acknowledged so far.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A restored workspace holds the same suggestions (Priority: P1)

A person restores a backup as a new workspace. Every version holds the same content as before. Every stored assistant
suggestion is linked to the same base version, its task and its proposal, and holds the same content. Matching history
and heads alone is not taken as proof of this.

**Why this priority**: an assistant suggestion that silently changed in a restore would be offered or accepted as if it
were the original one.

**Independent Test**: `backlog.r8_184.ac03`.

**Acceptance Scenarios**:

1. **Given** a workspace with a song, an alternative branch, two assistant suggestions (one pending, one rejected) and a
   person's approval, **When** it is backed up and the backup is restored as a new workspace, **Then** for every version
   its stored content identity equals the original's, and for every suggestion its base version, task, proposal, proposal
   status, stored content bytes and content identity equal the original's, compared one by one.
2. **Given** a planted twin workspace, built the same way with the same fixed ids, whose one suggestion's stored content
   differs while versions, heads and counts stay the same, **When** its restore is compared with the original, **Then** it names that suggestion as different.

---

### User Story 2 - A named snapshot restores to the same song, track by track (Priority: P1)

A person makes a named backup (reason "named", with a label) and later restores it. The backup is listed and verified
with its label. After the restore, the main head, every branch head, every named version and the content of every track
equal the original's.

**Why this priority**: the person checks a named snapshot by its name and its music. Equal counts alone would let a
changed note pass.

**Independent Test**: `backlog.r8_184.ac04`.

**Acceptance Scenarios**:

1. **Given** a workspace with two tracks, an alternative branch and a named version, **When** a named backup with a label
   is made, **Then** the backup list shows it with reason "named" and that label, and verification passes.
2. **Given** that backup restored as a new workspace, **When** the restored workspace is opened, **Then** its main head
   version and content identity, every branch head, every named version (name, version, content identity) and the track
   digest of every head (each track's identity, name and notes) equal the original's.
3. **Given** a planted twin workspace whose last main version differs in one note's velocity only, so the number of
   versions, tracks and notes is unchanged, **When** the track digest is compared, **Then** the difference is found and names that track.

---

### User Story 3 - A backup taken during an edit is refused or exact (Priority: P1)

While an edit is still being written, a backup request is refused with a clear, typed reason and leaves nothing behind.
After every acknowledged edit, a backup holds exactly the durable head and every acknowledged version. A damaged backup
is refused with a typed reason. A restore never overwrites an existing folder.

**Why this priority**: a backup that silently missed an acknowledged edit, or that half-published, would lose work the
person was told was saved.

**Independent Test**: `backlog.r8_184.ac05`.

**Acceptance Scenarios**:

1. **Given** an edit transaction open on the live workspace, **When** a backup is requested, **Then** it is refused with
   the typed busy error, and no backup folder and no staging folder exist afterwards.
2. **Given** three acknowledged edits on main and one on the alternative (each save returned success), **When** a backup is made after each
   acknowledgement, **Then** the backup's main head equals the live durable head at that moment and the backup contains
   every acknowledged version.
3. **Given** a published backup whose database file has one changed byte, **When** it is verified and then restored,
   **Then** both are refused with a typed hash or integrity error, and no restore target folder exists afterwards.
4. **Given** a restore target folder that already exists, **When** a backup is restored into it, **Then** the restore is
   refused with the typed "exists" error and the existing folder's content is unchanged.

### Edge Cases

- A suggestion whose stored content is missing from the restored copy counts as a difference, not as equal.
- A branch with no head (an empty branch) compares as "no head" on both sides.
- Physical power loss is out of scope: an interrupted process is simulated by an open transaction, which cannot prove
  safety against power loss.
- Raw transcripts are left out of backups by default. The comparison does not cover them.
- Deleting a backup folder never removes musical work: the live workspace is unchanged after the backup used in a test
  is deleted.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a backup and a restore as a new workspace, every version's stored content identity MUST equal the
  original's, compared version by version.
- **FR-002**: Every stored assistant suggestion MUST keep its base version, task, proposal, proposal status, content
  bytes and content identity, compared suggestion by suggestion. Matching history and heads MUST NOT be accepted in place
  of this comparison.
- **FR-003**: A named backup MUST be listed with reason "named" and its label, and MUST pass verification.
- **FR-004**: After restoring a named backup, the main head, every branch head and every named version MUST equal the
  original's.
- **FR-005**: The track digest (each track's identity, name and every note's identity, start, length, pitch and velocity)
  of every branch head MUST equal the original's, so that a single changed note is found even when all counts match.
- **FR-006**: A backup requested while an edit transaction is open on the live workspace MUST be refused with the typed
  busy error and MUST leave no backup or staging folder.
- **FR-007**: A backup made after acknowledged edits MUST hold the live durable head and every acknowledged version.
- **FR-008**: A backup with one changed byte MUST be refused by verification and by restore with a typed hash or
  integrity error, and the restore MUST leave no target folder.
- **FR-009**: A restore into an existing folder MUST be refused with the typed "exists" error and leave that folder
  unchanged.
- **FR-010**: A restore MUST never write the backup or the original workspace: after every restore, the backup still
  passes verification with the same file hash, and the original's snapshot summary is unchanged. Deleting a backup MUST
  leave the live workspace's musical work unchanged: its snapshot summary is equal before and after the deletion.
- **FR-011**: Existing workspaces, the schema and all goldens MUST stay byte-identical. The work is limited to tests
  unless a real gap in the product is found; any such gap is named in the plan.

### Key Entities

- **Suggestion linkage**: one stored assistant suggestion with its base version, task, proposal, proposal status,
  content bytes and content identity.
- **Track digest**: per branch head, a list of each track's identity, name and notes, used to compare two songs exactly.
- **Named backup**: a backup with reason "named" and a label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of versions and suggestions compare equal after a restore. The planted changed suggestion is found
  (1 of 1).
- **SC-002**: 100% of branch heads, named versions and track digests compare equal after a named restore. The planted
  changed note is found (1 of 1).
- **SC-003**: 0 backup or staging folders remain after a refused backup. 0 acknowledged versions are missing from any
  backup made after them.
- **SC-004**: 100% of damaged backups and restores into existing folders are refused with typed errors. 0 target folders
  remain after a refused restore.
- **SC-005**: 0 changed bytes in existing goldens, fixtures and the schema.

## Assumptions

- "Content identity" is the stored content hash of a version (its envelope) or of a suggestion (its stored content).
- The busy refusal is the existing typed store error for a second transaction while one is open. A restore reads only the
  backup, so the live-workspace refusal applies to the backup step of the procedure.
- The tests run offline on temporary folders and use no provider.
