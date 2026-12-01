# Feature Specification: MG-393 Workspace switcher

**Feature Branch**: `worktree-agent-ae993ddbb57e86810` (spec directory `393-mg-393-workspace-switcher`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-393 Workspace switcher: Compose, Edit, Arrange, Analyze, History tabs with persisted selection. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: One interaction to switch; state/transport shared. Preserve existing functionality and approved Round 3 decisions."

**Context**: MG-392 added one shared presentation model (revision-tagged song view, workspace and level view state)
and one command dispatcher. This feature adds the Studio 2.0 shell's workspace switcher: five task workspaces shown as
tabs under the header, each a page over the same song. The new shell is behind the migration flag `--shell=studio2`;
the classic studio stays the default until parity and recovery gates pass (AutoCreator section 7). The layered piano
roll, the arrangement timeline view and the classic single-track editors are hosted in the Edit and Arrange
workspaces.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: How is the new shell turned on while classic stays the default? → A: A start option `--shell=studio2` (also `--shell studio2`); the window option defaults to classic. The lead flips the default at the shell integration gate; no setting persists the shell choice yet.
- Q: Where is the workspace selection stored? → A: Per-user settings key `shell/workspace` (the same settings file as layouts and key bindings), written on each change after startup and read once at startup; never in the song or the workspace database.
- Q: What counts as "one interaction"? → A: One tab click, one key chord (Ctrl+1..Ctrl+5) or one menu command when the menu is already open, or one keyboard arrow press on the focused tab bar; each runs the same dispatcher command. The model check counts dispatches; the window test drives real tab clicks and key events.
- Q: Which editors move into which workspace now, and does anything disappear? → A: Edit hosts the layered roll (default tab) and the classic timeline + single-track roll (second tab, unchanged so Regenerate selection keeps working); Arrange hosts the arrangement timeline view. Every dock and menu stays; panel visibility per workspace belongs to MG-395.
- Q: How is "transport shared" demonstrated without a sound device? → A: The logical transport (no device) plays the song; the test checks play state, the same transport object and a non-decreasing position across 15 switches; actual audio output is owner-pending and not claimed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Switch workspace in one interaction (Priority: P1)

A musician moves between Compose, Edit, Arrange, Analyze and History with one click on a tab, one key (Ctrl+1 to
Ctrl+5) or one menu command (View > Workspaces).

**Why this priority**: The acceptance of this feature and the core of the Studio 2.0 layout (AutoCreator section 4).

**Independent Test**: For each workspace and each way of switching, a single input changes the visible workspace,
the selected tab, the checked menu entry and the status text.

**Acceptance Scenarios**:

1. **Given** the Compose workspace, **When** the Edit tab is clicked once, **Then** the Edit workspace is shown.
2. **Given** any workspace, **When** Ctrl+3 is pressed once, **Then** Arrange is shown and its tab is selected.
3. **Given** any workspace, **When** View > Workspaces > Analyze is chosen, **Then** Analyze is shown and checked.

---

### User Story 2 - Song, selection and transport are shared (Priority: P1)

While the song plays, the musician switches through all workspaces; playback continues without rewinding, the song,
its revision and the selection stay exactly as they were, and every workspace shows the same revision.

**Why this priority**: Second half of the acceptance; workspaces are views, never owners (MG-309 IA section 1).

**Independent Test**: Start playback and select a track, switch through every workspace three times, and verify play
state, non-decreasing position, the same transport object, unchanged song and revision, unchanged selection and all
workspace pages current.

**Acceptance Scenarios**:

1. **Given** the song is playing, **When** the workspace changes, **Then** playback continues and the position does
   not go back.
2. **Given** an edit is made in any workspace, **When** another workspace is shown, **Then** it shows the new revision.

---

### User Story 3 - The selected workspace is remembered (Priority: P2)

After closing and reopening the studio, the musician returns to the workspace last used. A damaged or unknown saved
value falls back to Compose with a short message.

**Why this priority**: "Persisted selection" in the scope; a per-user convenience.

**Independent Test**: Switch, restart the window with the same per-user settings, verify the workspace; write an
unknown value, restart, verify Compose and the message; verify the song never stores it.

**Acceptance Scenarios**:

1. **Given** Analyze was selected, **When** the studio is reopened, **Then** Analyze is shown.
2. **Given** an unrecognised saved value, **When** the studio opens, **Then** Compose is shown and a message says so.

---

### User Story 4 - Editors are hosted in their workspaces (Priority: P2)

The Edit workspace hosts the layered piano roll (default tab) and the classic single-track roll with its timeline
(second tab); the Arrange workspace hosts the arrangement timeline view. They work exactly as before and edit through
the document.

**Why this priority**: Brings the merged layered roll and timeline into the shell (lead brief).

**Independent Test**: The editors are children of their workspace pages; a layered-roll edit is one undo step and is
published to every page.

### Edge Cases

- Switching to the current workspace does nothing (no notification, nothing saved).
- The saved value is restored before any switch is saved, so startup never overwrites it.
- The classic shell (default) and an unknown `--shell` value show no workspace tabs; existing tests and keys are
  unchanged there.
- A read-only song (another instance holds the workspace) can still be viewed in every workspace.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST accept a shell choice `classic` (default) or `studio2`; any other value MUST start the
  classic shell with a message.
- **FR-002**: The Studio 2.0 shell MUST show five workspace tabs labelled Compose, Edit, Arrange, Analyze, History in
  one row under the header, with spoken names "<Name> workspace".
- **FR-003**: Each workspace MUST be selectable by one tab click, one key (Ctrl+1..Ctrl+5) or one View > Workspaces
  command; all three run the same dispatcher command `actionWorkspace<Name>`.
- **FR-004**: Switching MUST change only the visible page, the selected tab, the checked menu entry and the status
  text; it MUST NOT change the song, revision, selection, transport state or position.
- **FR-005**: Every workspace page MUST read each published revision (all five current after every change).
- **FR-006**: The selected workspace MUST be saved per user (`shell/workspace`) on every change after startup and
  restored at startup; unknown values restore Compose and show a message; the song never stores it.
- **FR-007**: The Edit workspace MUST host the layered roll (with its piano keyboard and key audition through the
  shared transport) and the classic timeline and single-track roll; the Arrange workspace MUST host the arrangement
  timeline view; both share one track selection and active track.
- **FR-008**: All existing menus, actions, keys and panels MUST remain available in the Studio 2.0 shell.

### Non-Goals

- Presentation levels and per-workspace panel layouts (MG-395), the Simple Compose page (MG-394), the transport bar
  (MG-396), the global project header (MG-397), detachable workspaces.

### Key Entities

- **Workspace selection**: one of the five workspaces; per-user setting `shell/workspace`.

### Data ownership

The song belongs to the document / song workspace. Workspace selection is a per-user view preference.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of switches between any two workspaces take exactly one interaction (125 dispatch pairs x sources
  in the model check; tab, key and menu in the window).
- **SC-002**: Across 15 switches during playback, playback never stops or rewinds and the song text, revision and
  selection serial are unchanged (100%).
- **SC-003**: The workspace chosen before a restart is shown after it (3 restarts checked).
- **SC-004**: All existing classic-shell tests pass unchanged.

## Assumptions

- Ctrl+1..Ctrl+5 and View > Workspaces follow the MG-309 IA; no existing window key uses Ctrl+digits.
- Classic stays the default; the lead flips the default at the shell integration gate.
