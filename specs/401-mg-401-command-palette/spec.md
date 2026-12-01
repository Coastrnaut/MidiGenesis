# Feature Specification: MG-401 Command palette

**Feature Branch**: `worktree-agent-ade5b958be22aaf8b` (spec directory `401-mg-401-command-palette`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-401 Command palette: Search actions by familiar music terminology and keyboard aliases. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No unavailable command presented as executable; keyboard tests. Preserve existing functionality and approved Round 3 decisions."

**Context**: The studio has about 60 window commands (menus File, Edit, Generate, Tools, Transport, View, Help; MG-527
keyboard action map) plus the Studio 2.0 shell commands (workspaces, level, transport). The information architecture
(MG-309) names "command search (Ctrl+K)" that lists every action by its glossary label, including panels. Commands are
started through menus, keys and buttons; the Studio 2.0 shell dispatcher (MG-392) already accepts a "search" source.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which reasons are shown for unavailable commands? → A: The most specific known one: "Nothing to undo"/"Nothing to redo" for undo/redo, the dispatcher's refusal code text ("No song yet", "The song is read-only") for dispatcher commands, the action's status tip when it has one, otherwise "Not available now".
- Q: Is the palette a modal dialog? → A: A small frameless popup over the window that takes keyboard focus while open (like a menu) and closes on Escape, Enter or focus loss; it never blocks other windows and opens only on the person's request (Ctrl+K or Tools > Command palette...).
- Q: Does it exist in the classic shell? → A: Yes: it reads the same keyboard action map, so both shells get it; studio2 adds its dispatcher commands (workspaces, level, transport).
- Q: How are aliases maintained? → A: A Qt-free table keyed by command id (e.g. actionExportProductionMidi: bounce, render, daw export; actionRegenerate: regen, reroll, redo selection; actionPlay: play, start, playback), with a test that every alias key is a known command id and that at least 30 alias terms exist.
- Q: Are results reordered by usage? → A: No: deterministic ranking only (no stored history), so keyboard tests and screen-reader users get stable orders.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find and run a command by name or music term (Priority: P1)

The musician presses Ctrl+K, types "loop", "bounce", "regen", "tempo" or "new song", sees matching commands with their
menu path and shortcut, moves with the arrow keys and presses Enter; the command runs exactly as from its menu.

**Why this priority**: Core value; keyboard tests are part of the acceptance.

**Independent Test**: Open the palette by Ctrl+K, type a query, Enter: the same command runs as its menu action
(same object, same effect); Escape closes without running anything.

**Acceptance Scenarios**:

1. **Given** the palette is open, **When** "bounce" is typed, **Then** export commands are listed first because
   "bounce" is a music alias of export.
2. **Given** a result is selected, **When** Enter is pressed, **Then** the palette closes and the command runs once.

---

### User Story 2 - Unavailable commands never look executable (Priority: P1)

Commands that cannot run now (disabled action, nothing to undo, no song, read-only song, refused by the dispatcher) are
listed as "Unavailable" with the reason; Enter on them runs nothing and says why.

**Independent Test**: For every window command, the palette's available flag equals the command's current enabled state;
Enter on an unavailable entry runs nothing (action trigger count unchanged).

---

### User Story 3 - Learn the shortcut (Priority: P2)

Each result shows its keyboard path (shortcut and menu access keys) so the musician can learn it.

### Edge Cases

- Empty query: all available commands in menu order, unavailable ones after them.
- No match: "No command matches '<text>'" and nothing selected.
- Commands inside panels (panel-scoped shortcuts) are not listed unless they are window commands; panels themselves are
  listed through their View > Panels commands.
- The palette must not trigger itself (its own command is not listed as a result).
- Rebinding keys (MG-527 editor) updates shown shortcuts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Ctrl+K (command `actionCommandPalette`, Tools menu "Command palette...") MUST open the palette in both
  shells; Escape closes it; focus returns to where it was.
- **FR-002**: The palette MUST list every window command of the keyboard action map (plus shell commands in studio2)
  with label, menu path, keyboard path and availability.
- **FR-003**: Search MUST match the label, the menu path, glossary aliases and music-term aliases (at least 30 alias
  terms), case-insensitively, ranking exact > prefix > word prefix > alias > in-order letters.
- **FR-004**: An entry MUST be marked available only when its command is enabled and visible now (and, for dispatcher
  commands, accepted by the dispatcher); unavailable entries show the reason and running them does nothing.
- **FR-005**: Running an entry MUST trigger the same command object as its menu (dispatcher commands with source
  "search"), exactly once.
- **FR-006**: The whole palette MUST be keyboard-operable (type, Up/Down, Page Up/Down, Home/End, Enter, Escape) with
  spoken names for the field and the list, and each row's spoken text includes availability.
- **FR-007**: Search and ranking MUST be usable without the GUI toolkit; the palette contacts nothing and stores no
  history.

### Non-Goals

- Fuzzy natural-language commands ("make the bass louder"), command history, user-defined aliases.

### Key Entities

- **Palette entry**: id, label, menu path, keyboard path, aliases, available, reason.
- **Match**: entry, score, matched field.

### Data ownership

Commands belong to the window (actions) and the dispatcher; the palette reads them at open time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of window commands appear in the palette; 0 unavailable commands are marked executable over a
  state matrix (no song, song, undo available, read-only).
- **SC-002**: At least 20 music-term queries find their intended command in the first 3 results.
- **SC-003**: Keyboard-only tests open, search, select and run commands, and Enter on an unavailable entry runs nothing.
- **SC-004**: Keyboard map, focus traversal and naming tests pass with the new command.

## Assumptions

- Ctrl+K is free in the keyboard action map (checked by the map's conflict test).
