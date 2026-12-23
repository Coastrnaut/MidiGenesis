# Feature Specification: The studio does not save into a song folder known to be damaged

**Feature Branch**: `fix/recheck-studio-2`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4049 (dependency MG-564; re-check MG-564 G1). The studio opens a song folder, reads the newest version and starts
storing (the session start mark, recovery marks, budget recovery, edits) without checking the file's integrity, so new work goes
into a file known to be damaged. The command-line tools refuse the same file. A damaged newest version is refused at open and
leaves nothing to look at. MG-4113 (the save-time check does not grow with the history) goes in the same change, with its own
spec folder.

## Clarifications

### Session 2026-12-22

- Q: Must the open wait for the check before the song becomes writable, or may the song be writable while the check still
  runs? → A: The check is one step of the open, before anything is stored; it runs off the window's thread and the window keeps
  answering (the open's progress shows "Checking the song file"), and the song becomes writable only after a clean result. This
  keeps the file byte-identical for a damaged song and means "not slowed on the UI thread" as "the window is never blocked".
- Q: How is the damage named to the person? → A: One notice and the status bar: "The song file is damaged: <first problem>
  (and N more). Nothing is stored into it." followed by the three ways on with their menu names (Look read-only is the open
  window itself; File > Restore Backup as New Workspace; Save Recovery Copy). The problem text is the integrity report's own line.
- Q: Does the studio follow the same rule as the command line (MG-4113 AC-4)? → A: Yes, one rule: the whole history is checked
  when a song is opened (and on health and backup); each later write checks the current version and everything that write
  uses (MG-4113). The studio's open check is the whole-history check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A damaged song is named and nothing more is stored into it (Priority: P1)

The person opens a song whose file has one damaged older version. Before anything is stored, the studio finds the damage,
names it, and offers a way on: look at the song (read-only), restore a backup as a new workspace, or save a recovery copy. An
edit is not stored and says why. The song file is unchanged byte for byte.

**Why this priority**: new work written into a file known to be bad can be lost with it; the command-line tools already refuse.

**Independent Test**: the studio window offscreen opens a song folder the test damaged (one changed byte in the stored music of
an older version); the notice and the status bar are read; an edit is tried; the database bytes are compared before and after.

**Acceptance Scenarios**:

1. **Given** a song folder with one damaged older version, **When** the person opens it, **Then** the status bar and one notice
   name the damage (the problem found) and the three ways on, and the song is shown read-only.
2. **Given** that open song, **When** the person makes an edit, **Then** it is not stored, and the studio says it was not stored
   because the song file is damaged.
3. **Given** that open song, **When** the window is closed, **Then** the database file is byte-identical to before the open.
4. **Given** that open song, **When** the person saves a recovery copy, **Then** a new file outside the song folder holds the
   music shown, and the song folder is unchanged.

### User Story 2 - A damaged newest version can be looked at (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a song folder whose newest version is damaged, **When** the person opens it, **Then** the studio opens it read-only
   on the newest version that reads intact, says which version is shown and that the newest one is damaged, and offers the same
   ways on; nothing is stored.

### User Story 3 - An undamaged song works as before (Priority: P1)

**Acceptance Scenarios**:

1. **Given** an undamaged song, **When** the person opens it and edits, **Then** every edit is stored as a version as before.
2. **Given** an undamaged song, **When** it opens, **Then** the window keeps answering while the check runs (the check never runs
   on the window's own thread), and the song is writable once the check has found no problem.

### Edge Cases

- The check itself cannot run (the file cannot be read): treated like damage (nothing is stored; the reason is named).
- Another instance holds the song: the existing read-only second opener is unchanged; the check result is still shown.
- The person cancels the open while the check runs: nothing is stored (the existing cancel rule).
- A new, empty song folder: there is nothing to check; it is created as before.
- The person chose "Open read-only" in the recovery question: unchanged; the check still names damage if found.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before the studio stores anything into an opened song, it MUST check the song file's integrity (the same report the
  command-line health check uses).
- **FR-002**: When the check finds a problem or cannot run, the studio MUST store nothing into that song in this session, show the
  song read-only, and name the problem and three ways on: look read-only, restore a backup as a new workspace, save a recovery copy.
- **FR-003**: An edit to such a song MUST NOT be stored and MUST say that it was not stored because the song file is damaged.
- **FR-004**: The database file MUST stay byte-identical from before the open to after the window closes, for a damaged song.
- **FR-005**: A damaged newest version MUST open read-only on the newest version that reads intact, naming which version is shown.
- **FR-006**: An undamaged song MUST open writable and store edits as before.
- **FR-007**: The check MUST be a step of the open before anything is stored, run off the window's thread, and the window MUST
  keep processing input while it runs; the song becomes writable only after a clean result.
- **FR-008**: The acceptance test MUST go the person's way (studio window offscreen, a damaged song folder made by the test), and a
  planted fault (no check after the open) MUST make it fail.

### Key Entities

- **Damage report**: the problems the integrity check found (text per problem), the time of the check and whether the check ran.
- **Damage notice**: one notice: "The song file is damaged: <first problem> (and N more). Nothing is stored into it." and the
  three ways on with their menu names.

## Success Criteria *(mandatory)*

- **SC-001**: For a song with one damaged older version: 1 notice naming the damage and the 3 ways on; 0 versions stored; the
  database bytes before and after are equal.
- **SC-002**: For a damaged newest version: the window shows an intact earlier version, read-only, and names it.
- **SC-003**: For an undamaged song: the open ends writable, an edit is stored as 1 new version, and the window answers input
  during the check.

## Assumptions

- "Restore a backup as a new workspace" and "save a recovery copy" are the studio's existing actions; this feature offers them, it
  does not change them.
- History is append-only, so no good version is overwritten today; the harm is new work going into a bad file.
- The check's cost on long histories is MG-4113's subject (same change).
- The test damages its own song folder in a temporary location; no user song is touched.
