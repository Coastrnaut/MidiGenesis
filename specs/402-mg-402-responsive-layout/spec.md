# Feature Specification: MG-402 Responsive layout

**Feature Branch**: `worktree-agent-af76bc302c08bd6af` (spec directory `402-mg-402-responsive-layout`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-402 Responsive layout: Support resizable splitters, collapse panels and 1280x720 minimum viewport. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No inaccessible critical controls under DPI 100/150/200%; screenshots from real host. Preserve existing functionality and approved Round 3 decisions."

**Context**: The Studio 2.0 shell (`--shell=studio2`, MG-392..MG-401) shows a header (workspace tabs, project
header, global transport, level toggle) above five workspace pages, with the studio's docked panels around the centre.
MG-534 proved that the classic default layout fits 1280x800 at 100..200% scale. The shell must now adapt to a small
window: the musician can resize the parts of the Edit page, fold whole panel areas away and back, and on a 1280x720
window every critical control is still visible, unclipped and operable at 100%, 150% and 200% display scale.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which controls are "critical"? → A: The header controls (workspace tabs, every control of the project header and
  the global transport, the level toggle, the command palette entry if present) plus each workspace page's primary
  controls (Compose: brief field and Create button; Edit: the editor tabs and the roll; Arrange: the timeline;
  Analyze: the two Show buttons; History: Undo, Redo and the revision list). The list is a fixed table in the
  contract and the test; panels inside docks are covered by the MG-534 clip scan of the visible docks.
- Q: What keys fold the panel areas? → A: Ctrl+F7 / Ctrl+F8 / Ctrl+F9 fold or unfold the left, right and bottom
  areas; Ctrl+F11 toggles "Focus on editor" (all three). Ctrl+Alt+arrows were rejected (the layered roll uses
  Ctrl+Alt+Left/Right for edge resizing, and Ctrl+Alt is AltGr on many layouts). All are checked against the MG-527
  key map and shown in View > Panel areas.
- Q: When does automatic folding happen and in what order? → A: When the workspace page would fall below its
  comfortable working area (800x360 logical; revised from 640x300 during implementation, because the widgets' hard
  minimums already keep the page above 640x300, so a lower threshold never acted) the shell folds the bottom area while
  the height is short, then the right and the left area while the width is short, and says which in the status bar;
  when the window grows, only automatically folded areas come back, in reverse order, if they fit. An area the
  musician brings back after an automatic fold is not folded automatically again until the window has room for every
  area.
- Q: How are "screenshots from real host" produced? → A: A capture mode of the responsive-layout test, run on the
  Windows platform of the build host at scale 1, 1.5 and 2, saves window renders of the shell at 1280x720 logical;
  they are labelled as window renders (not monitor photographs) and the run date and command are recorded.
- Q: Is the divider layout per workspace? → A: The Edit page splitter is per level (only the Edit page has one);
  fold state is per workspace and level, next to the saved dock layout of MG-395.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Everything critical fits a 1280x720 window (Priority: P1)

On a 1280x720 window (or a larger screen at 150% or 200% scale that gives 1280x720 logical pixels), in every
workspace at both levels, the musician can see and use the workspace tabs, the transport, the save state, the level
toggle and the workspace's own primary controls without anything cut off.

**Why this priority**: The acceptance of this feature.

**Independent Test**: For each scale (100/150/200%), workspace (5) and level (2), show the studio at 1280x720 logical;
every critical control is visible, inside the window and not clipped; the window needs no more than 1280x720.

**Acceptance Scenarios**:

1. **Given** a 1280x720 window, **When** any workspace and level is shown at any of the three scales, **Then** no
   critical control is hidden, outside the window or below its minimum size.
2. **Given** a 1280x720 window, **When** the professional panels are shown, **Then** the centre editor keeps at least
   its minimum working area (panel areas fold away automatically if needed and say so).

---

### User Story 2 - Resize the parts of the Edit page (Priority: P1)

In the Edit workspace the musician drags the dividers between the arrangement strip, the piano roll and the velocity
and controller lanes to give the roll more room; the sizes are kept for the level and restored next time.

**Independent Test**: Move the dividers; the parts change size, the roll never gets smaller than its minimum,
the sizes survive a restart and a reset restores the default.

---

### User Story 3 - Fold panel areas away and back (Priority: P1)

The musician folds the left, right or bottom panel area (or all of them, "focus on the editor") with a menu command,
a key or a header button, and unfolds it again with the same panels as before. Folding never closes a panel's work,
never changes the song and is remembered per workspace and level.

**Independent Test**: Fold each area; its panels disappear and the centre grows; unfold; exactly the same panels
return in front. The song revision is unchanged throughout.

---

### User Story 4 - Real screenshots (Priority: P2)

The project keeps actual captures of the shell at 1280x720 at 100%, 150% and 200% scale, taken on the real Windows
host, for review.

**Independent Test**: The capture run writes the images with their scale and size in the file name; the doc
lists them with the run date and method.

### Edge Cases

- Window smaller than 1280x720: supported on a best-effort basis (panel areas fold first); not guaranteed.
- Window grows again: areas folded automatically come back; areas the musician folded stay folded.
- A panel shown through View > Panels while its area is folded: the area unfolds (the musician asked to see it).
- Saved fold state or divider sizes unreadable or from another version: ignored, default used, nothing else changes.
- Floating (undocked) panels are not folded (they are not in an area).
- Folding never stops playback, a running AI task or a dialog.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Edit page MUST put the arrangement strip, the piano roll area and the velocity and controller lanes
  in one vertical resizable splitter; the roll area MUST NOT collapse to zero and keeps a minimum working size; the
  others MAY be collapsed by dragging. Dividers are pointer controls; the keyboard equivalents for more editor room
  are the fold commands (FR-003) and the Simple level (roll only), both reachable by key.
- **FR-002**: Divider sizes MUST be saved per level as a view preference and restored; unreadable values are
  ignored; Reset layout restores the default sizes.
- **FR-003**: The shell MUST offer fold/unfold commands for the left, right and bottom panel areas and "Focus on
  editor" (all three), from the View menu and keys (conflict-free with the keyboard map), with the state checked.
- **FR-004**: Unfolding an area MUST restore exactly the panels that were visible (and in front) when it was folded.
- **FR-005**: Fold state MUST be saved per workspace and level as a view preference; showing a panel of a folded
  area through View > Panels MUST unfold that area.
- **FR-006**: When the window is too small for the centre minimum plus the visible panel areas, the shell MUST fold
  areas automatically (bottom while the height is short, then right, then left while the width is short; centre minimum 960x420 (raised from 800x360 by MG-403: with the token theme applied at start the shell's own minimum width rose above 800, so an 800-wide threshold could no longer act); an area the musician brought back is left alone), tell the musician in the status bar, and unfold only
  automatically folded areas when room returns.
- **FR-007**: At 1280x720 logical pixels, for every workspace and level, the critical controls (named in the
  contract) MUST be visible, inside the window and not clipped, and the window's minimum size MUST NOT exceed
  1280x720.
- **FR-008**: Folding, unfolding and resizing MUST NOT change the song, its revision, the transport state or any
  panel's content.

### Non-Goals

- Changes to the classic shell layout (MG-534 covers it); per-monitor scale changes while running (owner-pending);
  touch layouts; detachable windows (MG-405); theme (MG-403).

### Key Entities

- **Fold state**: per workspace and level: which areas are folded by the musician and which automatically, and the
  panels each folded area had visible.
- **Edit page sizes**: per level: the splitter sizes.

### Data ownership

Both are per-user view preferences in the studio settings, never part of the song or workspace database, never
exported. (MG-404 later moves per-project view restore.)

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 inaccessible critical controls across 3 scales x 5 workspaces x 2 levels at 1280x720.
- **SC-002**: Fold then unfold returns the identical visible-panel set in 100% of cases for all areas, workspaces and
  levels.
- **SC-003**: The song revision is identical before and after every fold, unfold, resize and divider move.
- **SC-004**: At least 3 actual screenshots (one per scale) from the real host are kept with their method stated and their actual logical window size.
- **SC-005**: All existing shell tests and the MG-534 scaling tests still pass.

## Assumptions

- "DPI 100/150/200%" is exercised with the toolkit scale factor (as in MG-534); real-monitor runs are owner-pending.
- Screenshots are window renders on the real Windows host platform (not the offscreen platform), not photographs of
  a monitor; this is stated wherever they are shown.
- 1280x720 is the logical window size; the header and status bar count against it.
