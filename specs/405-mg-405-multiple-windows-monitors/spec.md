# Feature Specification: MG-405 Multiple windows/monitors

**Feature Branch**: `worktree-agent-af76bc302c08bd6af` (spec directory `405-mg-405-multiple-windows-monitors`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-405 Multiple windows/monitors: Support detachable editor/analysis views using shared transport and workspace. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Closing auxiliary view never stops session or loses work. Preserve existing functionality and approved Round 3 decisions."

**Context**: The Studio 2.0 shell has one window. Docked panels can already float (Qt docks), but the editors live in
the central workspace pages. A musician with two monitors wants the piano roll on one and the arrangement or analysis
on the other, both showing the same song, the same transport and the same selection, with no second copy of the music.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which views can be detached? → A: A layered piano-roll editor and an analysis summary, each as its own window
  (View > Open editor window, View > Open analysis window); at most two of each at a time. Docked panels keep Qt's own
  float button.
- Q: What does an editor window share with the main window? → A: The one document (every gesture one undo step, same
  lock checks), the shared selection and the one transport; its own zoom and scroll; the track layers copied from the
  main roll when it opens.
- Q: What happens to the windows when the main window closes? → A: They close with it (they are views of its song);
  their placement is remembered.
- Q: Where does a window reopen? → A: At its saved rectangle if a 64x32 part of its title strip is on a current monitor,
  else moved onto the monitor it overlaps most (or the primary one), shrunk to fit.
- Q: How are the windows reached by keyboard? → A: Through View > Open editor window and View > Open analysis window
  (access keys, no default shortcut to avoid new key conflicts) and the command palette; an open window is closed with
  the system close command (Alt+F4) and, being a separate window, is reached with Alt+Tab.
- Q: What does closing an auxiliary window stop? → A: Nothing but that view: playback, running jobs, pending saves and
  the song stay; edits made in it are already committed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Editor on a second monitor (Priority: P1)

The musician opens an editor window, moves it to the second monitor and edits notes there while the main window shows
the arrangement; both show the same song immediately; closing the editor window loses nothing and stops nothing.

**Independent Test**: Edit in the auxiliary roll; the main window's song and revision show the edit; undo in the main
window undoes it; close the window during playback: the transport keeps playing, the song keeps the edit, the save
state is unchanged.

### User Story 2 - Analysis beside the editor (Priority: P2)

An analysis window shows the summary of the current revision and follows every change.

**Independent Test**: The analysis window's revision equals the published revision after each edit.

### User Story 3 - Windows come back where they were (Priority: P3)

A reopened window returns to its last place, or onto a monitor that still exists.

**Independent Test**: The placement rule maps saved rectangles on removed monitors onto existing ones (table).

### Edge Cases

- A third editor window: refused with a message (limit two of each).
- The song changes while a window is open: the window reads the new revision; no stale overwrite (edits go through the
  same stale-token check).
- A read-only workspace: the editor window refuses edits exactly as the main roll does.
- A saved rectangle on a monitor that was unplugged: moved onto an existing monitor.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Studio 2.0 shell MUST open up to two editor and two analysis windows from the View menu, each a view
  of the one song through the shared presentation model.
- **FR-002**: An editor window MUST edit only through the one document (one undo step per gesture, lock and stale
  checks) and share the selection and transport.
- **FR-003**: Closing an auxiliary window MUST NOT stop playback, cancel jobs, change the song, the revision, the undo
  history or the save state.
- **FR-004**: Window placement MUST be remembered per kind and slot and restored onto a monitor that exists.
- **FR-005**: Auxiliary windows MUST close with the main window, and their views MUST be detached from the presentation
  model when they close.

### Non-Goals

- Detaching arbitrary workspace pages; a second transport; per-window songs.

### Data ownership

Windows own no music. Placement is a per-user view preference.

## Success Criteria *(mandatory)*

- **SC-001**: An edit in an auxiliary editor is visible in the main window within one event loop turn and is one undo step.
- **SC-002**: Closing an auxiliary window during playback leaves the transport playing and the revision unchanged (0
  changes in 10 open/edit/close cycles beyond the edits made).
- **SC-003**: The placement rule passes a table of at least 8 monitor layouts.
- **SC-004**: Existing shell and roll tests pass unchanged.

## Assumptions

- Real second-monitor placement is owner-pending; tests use the placement rule and offscreen windows.
