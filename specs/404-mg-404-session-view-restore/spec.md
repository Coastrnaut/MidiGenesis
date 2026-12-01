# Feature Specification: MG-404 Session view restore

**Feature Branch**: `worktree-agent-af76bc302c08bd6af` (spec directory `404-mg-404-session-view-restore`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-404 Session view restore: Save zoom, selected workspace, inspector and visible tracks per project/branch. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Reopen restores preferences without altering music revision. Preserve existing functionality and approved Round 3 decisions."

**Context**: The Studio 2.0 shell remembers the last workspace and level per user (MG-393/MG-395) and dock layouts per
workspace and level, but not where the musician was in a particular song: the piano-roll zoom and scroll, which tracks
were shown or hidden and which was active, and whether the context inspector was open. The song workspace schema
(MG-319) already has a `view_preferences` table (scope, key, value up to 4096 bytes) that nothing uses yet.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: When is the view saved? → A: About one second after the last view change (workspace, level, zoom or scroll,
  track visibility or active track, inspector shown or hidden), and once more when the window closes or another
  project is opened; never on every mouse event.
- Q: Does saving the view write an event or audit record? → A: No. It writes only the view preference row; revisions,
  events, decisions and the save-state tracker are untouched (the history must not fill with view noise).
- Q: Which view wins at open: the per-user last workspace or the project's? → A: The project's (for that branch) when
  one is saved; otherwise the per-user last workspace and level (MG-393/MG-395) stay as before.
- Q: Which scroll is restored when the window size differs? → A: The saved scroll, clamped by the roll's own bounds;
  zoom and row height exactly.
- Q: How is a .mgproj file identified without storing its path? → A: By a SHA-256 of its absolute path (first 16 hex
  digits) as the settings key; the view value holds no path.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Reopen a song where I left it (Priority: P1)

The musician closes the studio while working on a song in the Edit workspace, zoomed into bars 9-12, with the drums
hidden and the bass active and the inspector open; on reopening that song the studio shows exactly that view. The song
itself, its revision and its history are unchanged by saving or restoring the view.

**Independent Test**: Set a view, close, reopen: workspace, level, zoom, scroll, hidden tracks, active track and
inspector match; the revision token and the revision count are identical before and after.

### User Story 2 - Each branch keeps its own view (Priority: P2)

Two branches (e.g. main and an autonomous draft) each remember their own view; switching or reopening a branch
restores that branch's view.

**Independent Test**: Different views saved for two branches are restored per branch.

### User Story 3 - Song files without a workspace (Priority: P3)

A song opened from a .mgproj file remembers its view for that file on this computer (per user), keyed so that the
file's path is not written in plain text.

**Independent Test**: Two files keep different views; an untitled song keeps none.

### Edge Cases

- Saved view damaged, too large or of another version: ignored, the current view stays, a status message says so.
- Hidden or active tracks that no longer exist: dropped; restore never invents tracks or hides all tracks.
- Read-only workspace (opened by another window): the view is restored but never written.
- Saving the view fails (disk full, locked): the music is unaffected; a non-modal notice; no retry storm.
- The song changes while the view is restored: restore never commits anything.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shell MUST save the view (workspace, level, roll zoom and scroll, hidden tracks, active track,
  inspector open) per project and branch, debounced after changes and at close.
- **FR-002**: Opening or attaching a project MUST restore its saved view for the current branch, overriding the
  per-user last workspace and level for that song.
- **FR-003**: Saving and restoring MUST NOT create a revision, change the branch head, the score, the plan, locks, the
  undo history or the save state of the song.
- **FR-004**: In a song workspace the view MUST be stored in the workspace's view preferences (scope per branch); for a
  .mgproj file in the per-user settings keyed by a hash of the absolute path; untitled songs store nothing.
- **FR-005**: Damaged, over-size or foreign-version views MUST be ignored without changing the current view.
- **FR-006**: References to missing tracks MUST be dropped on restore.
- **FR-007**: A read-only workspace MUST never be written.

### Non-Goals

- Undo of view changes; syncing views between computers (the archive excludes nothing new: view preferences already
  travel with the workspace database, the per-user file settings do not); dock layout per project.

### Key Entities

- **View session**: workspace, level, zoom (numerator, denominator), row height, scroll x/y, hidden track ids, active
  track id, inspector open; version 1; at most 4096 bytes.

### Data ownership

A view preference of the person, stored with the workspace (not part of any revision or export of the music) or in
the per-user settings for file projects.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of view fields restored after reopen in the attached and file cases.
- **SC-002**: 0 revision, head, history or score changes across 50 save/restore cycles.
- **SC-003**: Damaged values (at least 10 kinds) ignored with the current view kept.
- **SC-004**: Existing workspace, shell and roll tests pass unchanged.

## Assumptions

- The restored scroll is clamped by the roll's own bounds when the window is a different size.
- Workspace switching to a branch inside the studio is outside this feature (the studio opens the main branch); branch
  views are covered at the service level and by reopening a branch.
