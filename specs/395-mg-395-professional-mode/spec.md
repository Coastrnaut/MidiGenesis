# Feature Specification: MG-395 Professional mode

**Feature Branch**: `worktree-agent-ae993ddbb57e86810` (spec directory `395-mg-395-professional-mode`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-395 Professional mode: Expose track manager, arrangement, piano roll, inspector and analysis in configurable layout. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: All advanced existing functions available; no new project on mode switch. Preserve existing functionality and approved Round 3 decisions."

**Context**: The Studio 2.0 shell (MG-393, `--shell=studio2`) has five workspaces and the AI-first Simple level
(MG-394). AutoCreator section 4 adds a Professional level: arrangement timeline above the layered piano roll, left
track list, right inspector/composer, bottom velocity/controller lanes, evaluation and tools; workspace layouts are
saved and every existing function stays reachable (no feature removed by hiding docks). The merged arrangement panels
(track manager, section inspector, harmony, motif and energy lanes) and the roll's velocity and expression lanes have
no home in the studio window yet; this feature docks them in the Studio 2.0 shell.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: What does "configurable layout" store and where? → A: The arrangement of docks (QMainWindow state, versioned) per workspace and level under the per-user settings key `shell/layout/<workspace>/<level>`, written by View > Save layout and removed by View > Reset layout; never in the song.
- Q: What happens to panels the musician opens by hand in a level whose layout does not include them? → A: They stay open until the next workspace or level change, when the target layout (saved, else default) is applied.
- Q: How is "no new project on mode switch" demonstrated? → A: The test records the document object pointer, revision token, canonical song text, undo/redo availability, dirty flag, selection serial and transport state before 20 level switches (each workspace, both directions) and compares them after each switch.
- Q: How is "all advanced existing functions available" demonstrated? → A: Three checks: every catalogued panel has a Professional home (core layout check); every panel opens through View > Panels at both levels in the studio2 window; every classic key binding is present and unchanged in the studio2 window (keyboard map test).
- Q: What is the level switch's keyboard path? → A: Ctrl+Shift+L and View > Professional level (checkable, access key A), plus a checkable header button; the per-user setting `shell/level` restores it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Switch to Professional without touching the song (Priority: P1)

A musician switches from Simple to Professional (header toggle, Ctrl+Shift+L or View menu). The same song stays open:
same document, same revision, same undo history, same selection, same transport; only panels appear.

**Why this priority**: Acceptance "no new project on mode switch".

**Independent Test**: Record the document object, revision, song text, undo availability, dirty state, selection
serial and transport state; switch levels back and forth in every workspace; all are identical.

**Acceptance Scenarios**:

1. **Given** a song with an edit to undo, **When** the level is switched, **Then** undo still undoes that edit.
2. **Given** playback, **When** the level is switched, **Then** playback continues.

---

### User Story 2 - Every advanced function is available (Priority: P1)

In Professional mode every existing panel (16 classic docks) and the shell's arrangement docks have a home in at least
one workspace layout, every existing menu command and key works, and View > Panels opens any panel at both levels.

**Why this priority**: Acceptance "all advanced existing functions available".

**Independent Test**: For each panel in the catalog: present in the Professional layout of some workspace; opening it
through View > Panels works at both levels; every classic action exists with the same key in the Studio 2.0 window.

---

### User Story 3 - Professional layout per workspace (Priority: P1)

Edit shows Tracks, Track manager, the arrangement timeline above the layered roll, Chords and the Section inspector on
the right and velocity/expression lanes below the roll; Arrange shows the arrangement docks (track manager, section
inspector, harmony, motif and energy lanes, instrument, mixer); Analyze shows Quality and Evaluation; Compose shows the
workbench, session, MGL, generators and provider panels; History shows Library and Jobs.

**Independent Test**: For each workspace and level, the visible docks equal the default layout table.

---

### User Story 4 - Configurable layout (Priority: P2)

The musician rearranges panels, chooses View > Save layout and finds the arrangement again after switching away and
back or restarting; View > Reset layout restores the default for the current workspace and level.

**Independent Test**: Hide a default panel, save, switch away and back, restart: still hidden; reset: visible again.

### Edge Cases

- A saved layout from an older layout version is ignored (default used) rather than applied partially.
- The Library panel may be missing (library database unavailable); layouts skip missing panels.
- Panels opened from View > Panels while in Simple stay open until the next workspace or level change.
- Read-only song: arrangement panels still show it; edits are refused by the workspace as elsewhere.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shell MUST offer two levels, Simple (default) and Professional, switched by a header toggle,
  Ctrl+Shift+L and View > Professional level; the choice is a per-user setting restored at startup.
- **FR-002**: A level or workspace change MUST NOT create, reload, copy or replace the song, its undo history, revision,
  selection or transport state.
- **FR-003**: The shell MUST dock the track manager, section inspector, harmony lane, motif lane and energy curve panels
  and host the arrangement timeline above the layered roll and the velocity and expression lanes below it (Edit,
  Professional level).
- **FR-004**: Each workspace and level MUST have a default panel layout; Simple layouts are subsets of Professional
  layouts; the union of Professional layouts MUST cover every panel.
- **FR-005**: View > Panels MUST open every panel (including the new arrangement panels) at both levels.
- **FR-006**: Save layout MUST store the current arrangement for the current workspace and level (per-user, versioned);
  switching back MUST restore it; Reset layout MUST return to the default.
- **FR-007**: Every classic menu command, key and panel MUST remain available with unchanged keys in the Studio 2.0
  shell.

### Non-Goals

- New panels or functions, the context inspector (MG-398), dock consolidation (MG-399), detachable workspace windows,
  changes to the classic shell.

### Key Entities

- **Level**: Simple or Professional; per-user setting `shell/level`.
- **Panel layout**: visible panels per workspace and level; saved arrangement per workspace and level (view preference).

### Data ownership

Layouts and level are per-user view preferences, never part of the song. Panels display the document; they own no
music.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 differences in document identity, revision, song text, undo/redo availability, dirty state, selection
  and transport state across 20 level switches (2 per workspace, both directions).
- **SC-002**: 21 of 21 catalogued panels have a Professional home and open from View > Panels at both levels.
- **SC-003**: Every classic key binding is present and unchanged in the Studio 2.0 window (keyboard map comparison).
- **SC-004**: A saved layout survives a workspace round trip and a restart; reset restores the default (100%).

## Assumptions

- The arrangement panels are hosted as docks in the Studio 2.0 shell only; the classic window is unchanged.
- "Inspector" today = Chords panel plus the Section inspector; the selection-driven context inspector is MG-398.
