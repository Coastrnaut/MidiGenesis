# Feature Specification: MG-334 Library integration

**Feature Branch**: `worktree-agent-a54e08f268e5d07b4` (spec directory `334-mg-334-library-integration`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-334 Library integration: Index workspace IDs, recent projects, versions and interrupted sessions. Acceptance: index can be rebuilt without loss of songs; moved projects resolved safely."

**Design basis**: autocreator.md section 5 ("Library is rebuildable index only"; "Project database is authoritative");
ADR R3-0001 ownership table (library index never authoritative); MG-318 stable workspace IDs that survive rename and
moves; MG-325 project lock description (crashed-session diagnosis); MG-330 composer session record in checkpoint
drafts (interrupted tasks); MG-332 workspace command line.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: What counts as "versions" for an entry? → A: The number of distinct versions reachable from all branch heads
  (each branch walked along first parents, up to 1000 per branch), plus the branch count.
- Q: When a moved workspace is found, does resolve update the library automatically? → A: Yes, only when exactly one
  location holds the identity; the old location is replaced and the change reported.
- Q: How are missing entries removed? → A: Only by an explicit "forget" of that identity; rebuild never drops them.
- Q: Which composer session states count as unfinished? → A: Tasks queued, running or interrupted, or proposals
  staged or restaged (waiting for a decision).
- Q: Where does the library file live? → A: A path the caller passes (`--index FILE`); written atomically with the
  schema `mg.workspace.library/1`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See my songs, most recent first (Priority: P1)

The musician keeps song workspaces in one or more folders. A song library lists each workspace once, by its permanent
workspace identity, with its title, where it is, how many versions it has, when it last changed and when it was last
opened, most recently opened first.

**Why this priority**: Finding and reopening songs is the reason a library exists.

**Independent Test**: Create three workspaces in two folders, record openings of two; list the library: three
entries with correct titles, version counts and newest-change times, the two opened ones first in opening order.

**Acceptance Scenarios**:

1. **Given** workspaces under the configured folders, **When** the library is rebuilt, **Then** each appears once with
   identity, title, location, number of versions, number of branches and last change time.
2. **Given** recorded openings, **When** recent songs are listed, **Then** they are ordered by last opening, newest
   first, limited to the requested count.

---

### User Story 2 - Rebuild the library without losing songs (Priority: P1)

The library file is deleted, damaged or out of date. Rebuilding it from the folders lists every song again; no song
is changed, moved or deleted by the library, and the remembered "recently opened" times survive a rebuild when the
old library could still be read.

**Why this priority**: The library must never be a place where songs can be lost.

**Independent Test**: Rebuild, delete the library file, rebuild again: same identities; damage the library file:
reading it reports the damage and a rebuild restores every entry; workspace files are byte-identical throughout.

**Acceptance Scenarios**:

1. **Given** a missing or unreadable library file, **When** the library is rebuilt, **Then** every workspace under the
   folders is listed again and no workspace file was modified.
2. **Given** a readable older library, **When** rebuilt, **Then** last-opened times are kept for workspaces still found.
3. **Given** a library entry whose workspace is no longer found, **When** rebuilt, **Then** it is kept and marked
   missing (not silently dropped), so the musician can see it vanished.

---

### User Story 3 - Moved or copied projects are resolved safely (Priority: P1)

The musician moves a workspace folder or copies it. Opening a song from the library finds it by identity: if exactly
one workspace with that identity is found it is used and the library is updated; if two copies carry the same identity
the library does not guess and shows both; if the old location now holds a different song it is never opened in its
place.

**Why this priority**: Opening the wrong song, or silently picking one of two copies, could lead to edits in the wrong
place.

**Independent Test**: Move a workspace: resolve finds the new location. Copy a workspace: resolve reports two
candidates and picks none. Put another workspace at the old location: resolve reports the mismatch and does not
return it.

**Acceptance Scenarios**:

1. **Given** a moved workspace, **When** resolved, **Then** the single new location is returned and recorded.
2. **Given** two copies with the same identity and the remembered location gone, **When** resolved, **Then** the
   result is ambiguous with both locations and no choice is made; while the remembered location still holds the song,
   it is used and the other copies are listed.
3. **Given** a different workspace at the remembered location, **When** resolved, **Then** that location is rejected.
4. **Given** no workspace with the identity, **When** resolved, **Then** the result is missing.

---

### User Story 4 - Interrupted sessions are visible (Priority: P2)

The library marks songs whose last session ended without closing the workspace (crash) or that hold unfinished
composer work (tasks interrupted, proposals waiting for review), so the musician knows where to resume. Nothing is
resumed or sent automatically.

**Why this priority**: Resuming is a Round 3 journey, but marking is enough for the library.

**Independent Test**: A workspace whose lock description says "held" but no process holds it, and a workspace with a
session record containing a running task: both are marked interrupted with a reason; a cleanly closed one is not.

**Acceptance Scenarios**:

1. **Given** a crashed previous session, **When** indexed, **Then** the entry is marked interrupted ("closed without
   saving the session state").
2. **Given** a composer session record with unfinished tasks or pending proposals, **When** indexed, **Then** the entry
   is marked interrupted with counts.

### Edge Cases

- Folders that do not exist: reported, other folders still indexed.
- Damaged workspace in a folder: listed as unreadable with its location; never modified.
- Workspace held by another session: indexed read-only (inspection never takes the lock).
- Very deep folder trees: scan depth bounded; symbolic links are not followed.
- Library file written atomically; a failed write leaves the previous file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The library MUST key entries by workspace identity, never by path or title.
- **FR-002**: Each entry MUST hold title, location, versions count, branch count, newest sequence, last change time,
  last opened time (optional), interrupted flag and reason, and state (ok, missing, ambiguous, unreadable).
- **FR-003**: Rebuild MUST derive all song data from the workspaces only and keep last-opened times from a readable
  previous library; it MUST never write to a workspace.
- **FR-004**: An unreadable library MUST be reported, and a rebuild MUST replace it; songs are unaffected.
- **FR-005**: Entries not found on rebuild MUST be kept as missing until the musician removes them from the library.
- **FR-006**: Resolving an identity MUST return the remembered location only if it still holds that identity; else the
  single found location; else ambiguous (two or more) or missing; never a location holding another identity.
- **FR-007**: Recording an opening MUST update last-opened time and location of that identity only.
- **FR-008**: Interrupted state MUST be derived from the lock description (crashed session) and the composer session
  record (unfinished tasks or pending proposals); nothing is resumed or sent.
- **FR-009**: The library logic MUST work without Qt; workspace inspection uses the read-only path of MG-332.
- **FR-012**: The library file MUST hold only identities, titles, counts, times, interrupted reasons and the locations
  under folders the musician chose to index; never song content, credentials or account details.
- **FR-011**: Forgetting an identity MUST remove only its library entry, never the workspace.
- **FR-010**: The existing MG-105 file library database and its features MUST stay unchanged.

### Key Entities

- **Library entry**: one song by workspace identity with the fields of FR-002.
- **Library file**: a rebuildable JSON document listing entries; never authoritative.
- **Sighting**: one workspace found at one location during a scan.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After deleting the library and rebuilding, 100% of fixture songs are listed again.
- **SC-002**: 0 workspace files change during scan, rebuild or resolve (byte comparison).
- **SC-003**: 100% of move fixtures resolve to the new location; 100% of copy fixtures are reported ambiguous with no
  choice; 0 resolutions return a location holding another identity.
- **SC-004**: Interrupted fixtures are marked; cleanly closed fixtures are not (0 false marks).

## Assumptions

- The library file location is chosen by the caller (command option); the studio's recent-projects menu wiring is
  later shell work (MG-392..MG-406), not part of this feature.
- Scan depth default 4 below each folder; a workspace is a directory containing the workspace database file.
- Non-goals: editing songs from the library, deleting workspaces, cloud or network folders, merging the MG-105 file
  library into this index.
