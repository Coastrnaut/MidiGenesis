# Feature Specification: Bring a panel into reach and reset one layout only

**Feature Branch**: `feat/g-studio-window`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1660 (CAP-0237 AC-4): A command brings a dock into reach, so the inspector is reachable after a restored
layout, and resetting one layout leaves the other saved layouts unchanged. Test
`backlog.cap_0237.ac04_dock_reachable_reset_isolated` [fail: Reset changes other layouts, or the inspector stays
off-screen.]

## Clarifications

### Session 2026-12-20

Resolved by the agent with documented defaults (autonomous run, never asked; reversible).

- Q: Should the unreachable floating panel be moved onto a screen instead of docked? → A: Docked on its default side;
  a docked panel is always inside the window, and the musician can float it again. (FR-002)
- Q: Is the corrected placement saved at once? → A: No; it becomes part of the layout only when the musician saves the
  layout (View > Save layout), as for any other panel move.
- Q: Does the fix apply only to the Inspector? → A: To every panel shown through its show command; the Inspector is the
  tested case. (FR-001)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Get the inspector back after a restored layout (Priority: P1)

A musician once dragged the Inspector out as a floating panel on a second monitor and saved the layout. Today that
monitor is unplugged. When the saved layout comes back, the floating Inspector sits outside every screen. The musician
asks for the Inspector with its usual command (View > Panels, or the Inspector command). The Inspector comes back
docked in the window, visible and focused.

**Why this priority**: a panel the musician cannot see or reach is lost work time; the only way out today is to reset
the whole layout.

**Independent Test**: float the Inspector, move it outside every screen, save the layout, restore it, then run the
Inspector command and check the Inspector is visible inside a screen.

**Acceptance Scenarios**:

1. **Given** a restored layout in which the Inspector floats outside every screen, **When** the musician runs the
   command that shows the Inspector, **Then** the Inspector is docked in the window (its default dock side), visible
   and focused.
2. **Given** a floating panel that is on a screen, **When** the musician runs its show command, **Then** it stays
   floating where it is and is raised and focused (nothing the musician arranged on purpose is moved).

### User Story 2 - Reset one page's layout only (Priority: P1)

A musician has saved layouts for the Compose and the Edit pages, including the Edit page's editor split sizes. On the
Compose page they choose View > Reset layout. Only the Compose page's layout goes back to the default; the Edit page's
saved arrangement and split sizes are unchanged.

**Why this priority**: today Reset on any page also forgets the Edit page's split sizes, so a reset on one page
silently changes another.

**Independent Test**: save layouts on two pages, reset one, compare the other's saved values before and after.

**Acceptance Scenarios**:

1. **Given** saved layouts for the Compose and Edit pages at the same level, **When** the musician resets the Compose
   page's layout, **Then** the Edit page's saved panel arrangement and its editor split sizes are unchanged.
2. **Given** a saved Edit page layout, **When** the musician resets the Edit page's layout, **Then** its arrangement,
   folds and editor split sizes go back to the defaults.

### Edge Cases

- A panel partly on a screen (any visible part inside a screen's usable area) counts as reachable and is not moved.
- A panel that is hidden or tabbed behind another panel is shown and raised, as before.
- Layouts of the other presentation level (Simple / Professional) are never touched by a reset.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Showing a panel through its command (View > Panels, the Inspector command, or any button that asks for a
  panel) MUST make it visible and focused inside the usable area of a screen.
- **FR-002**: When the panel floats and none of it lies inside any screen's usable area, the command MUST dock it on
  its default side of the main window and say in the status line "<panel> was outside every screen; it is docked in
  the window again."
- **FR-003**: A floating panel that is at least partly on a screen MUST keep its floating position.
- **FR-004**: Reset layout MUST remove only the current page's saved values for the current level: its panel
  arrangement and folds, and the editor split sizes only when the current page is Edit.
- **FR-005**: Reset layout MUST leave every other page's and level's saved layout values byte-for-byte unchanged.
- **FR-006**: No new menu command and no change to the song are introduced.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a restored layout with an unreachable Inspector, one command makes it reachable (100% of tested
  cases).
- **SC-002**: Resetting one page's layout changes 0 saved values of any other page or level.
- **SC-003**: The test `backlog.cap_0237.ac04_dock_reachable_reset_isolated` passes.

## Assumptions

- "A command" is the existing show-panel command of each panel; the source asks for reachability, not a new menu
  entry.
- The editor split sizes are saved per level and used only by the Edit page, so they belong to the Edit page's layout.
- The default dock side of the Inspector is the right side of the main window (as the shell creates it).
