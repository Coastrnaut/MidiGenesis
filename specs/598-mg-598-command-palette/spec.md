# Feature Specification: MG-598 Command palette

**Feature Branch**: `598-mg-598-command-palette`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-598 Command palette: Ctrl+K palette searching every command, panel and setting with a one-line description. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: 100% of inventory commands reachable; keyboard only; descriptions checked against the catalogue. Preserve existing functionality and approved Round 3 decisions. Extends the MG-401 palette in both shells. Source of truth docs/round4/ux/ia-catalogue.json (help text <=200 chars, keys, home, covers). Built from the live QAction set plus the catalogue so it can never drift: a test fails if any inventory command is missing from the palette or a description differs from the catalogue. Category prefixes, visible shortcuts, 'Open panel: ...' entries (MG-583 decisions). Disabled commands show why. Settings entries open the right settings section through a seam (MG-600..602 builds the Settings window in parallel), routed to existing dialogs until then."

**Dependency and divergence**: Sequenced after MG-597 (Panels tab), which is built in parallel and not merged when this
was written. This feature does not depend on the Panels tab: "Open panel" entries open a panel where it lives today
through one opening seam that MG-597 can replace. The consolidated Settings window (MG-601) is also built in parallel;
settings entries go through a settings seam that routes to the existing dialogs and panels until it lands.

## Clarifications

### Session 2026-12-02

Autonomous run (worktree agent rules): recommended defaults recorded as reversible assumptions, not owner approvals. No
owner blocker.

- Q: Which catalogue text is the one-line description, `purpose` or `help`? → A: `help` (user-facing, at most 200 characters, no feature ids); `purpose` is the maintainers' text and is not shown.
- Q: How is a command homed in Settings (theme, MIDI devices, keyboard shortcuts) listed? → A: Once, with category "Settings" and its section; choosing it goes through the settings route, whose default runs the same command as its menu item. It counts as reaching that command.
- Q: How is a "show panel" command that a panel item covers (View > Roles > Catalog, View > Panels > Models) listed? → A: Once, as "Open panel: <panel>"; the default panel route runs that command, so it counts as reaching it and no duplicate command entry is listed.
- Q: How is "100% reachable, descriptions match" demonstrated? → A: A Qt GUI test builds the palette in each shell (offscreen), reads docs/round4/ux/ia-catalogue.json from the source tree and fails on any missing inventory command, panel or settings entry, any description that differs, or any entry whose route does nothing; a Qt-free core test covers entry building and matching.
- Q: Does the palette remember anything (recent commands, usage ranking)? → A: No. Nothing is stored or contacted; ordering is deterministic (MG-401 rule kept).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find and run any command by name (Priority: P1)

A person presses Ctrl+K in either shell, types part of a command name (or a familiar music word such as "loop" or
"bounce"), sees the matching commands with their category, one-line description and shortcut, and presses Enter to
run the highlighted one, all without the mouse.

**Why this priority**: It is the second path to every command (MG-584 design principle) and the acceptance target
"100% of inventory commands reachable".

**Independent Test**: Open the palette in each shell, query every inventory command by its name, run one, and check
that the same command as its menu item ran.

**Acceptance Scenarios**:

1. **Given** the studio is open, **When** the person presses Ctrl+K, **Then** the palette opens with the search field
   focused and every available command listed.
2. **Given** the palette is open, **When** the person types "undo", **Then** "Edit: Undo" is listed first with its
   description and "Ctrl+Z".
3. **Given** a command is highlighted, **When** the person presses Enter, **Then** the palette closes, the command runs
   through the same path as its menu item, and focus returns to where it was.
4. **Given** the palette is open, **When** the person presses Escape, **Then** it closes and nothing runs.

---

### User Story 2 - Understand why a command cannot run (Priority: P1)

A command that is unavailable (nothing to undo, song read-only, no song open) stays in the list, marked unavailable,
with the reason in words; choosing it never runs it and repeats the reason.

**Why this priority**: Hidden or silently failing commands break trust (MG-583 decisions on unavailable controls).

**Independent Test**: With an empty history, search "undo" and check the entry says unavailable with "Nothing to undo";
press Enter and check nothing ran and the reason is shown.

**Acceptance Scenarios**:

1. **Given** nothing can be undone, **When** "undo" is searched, **Then** the entry is marked unavailable with the reason.
2. **Given** an unavailable entry is highlighted, **When** Enter is pressed, **Then** nothing runs and the status line
   states the reason.

---

### User Story 3 - Open any panel by name (Priority: P2)

The person types a panel name ("approvals", "mixer") and chooses "Open panel: Approvals"; the panel is shown and
focused where it lives today.

**Why this priority**: Many panels are reachable only as dock tabs or through View > Panels (MG-584 audit).

**Independent Test**: For every catalogued panel of the current shell, the palette has one "Open panel:" entry; running
one shows that panel.

**Acceptance Scenarios**:

1. **Given** the Studio 2.0 shell, **When** "Open panel: Approvals" is chosen, **Then** the AI composer panel is shown
   with its Approvals tab current.
2. **Given** a catalogued panel that is not placed in the window yet, **When** it is searched, **Then** it is listed as
   unavailable with the reason that it is not placed yet.

---

### User Story 4 - Reach a setting by name (Priority: P2)

The person types "theme", "midi devices" or "shortcuts" and chooses a "Settings:" entry; the right settings place opens
(today the existing dialog or panel; after MG-601 the matching section of the Settings window).

**Why this priority**: Settings are scattered over menus and dialogs until MG-601 consolidates them.

**Independent Test**: Every catalogue item whose home is a settings section is listed with the "Settings" category and
its section; choosing one calls the settings route with that section and item.

**Acceptance Scenarios**:

1. **Given** the palette, **When** "Settings: Keyboard shortcuts" is chosen, **Then** the settings route receives
   section "keyboard" and today's route opens the keyboard shortcuts dialog.
2. **Given** a replacement settings route is installed (MG-601), **When** a settings entry is chosen, **Then** the
   replacement receives the section and item instead of the old dialog.

---

### User Story 5 - Descriptions never drift from the catalogue (Priority: P1)

A maintainer changes a command, a menu or the catalogue; an automated check fails when an inventory command is missing
from the palette, when an entry's description differs from the catalogue, or when a catalogue panel or setting has no
entry.

**Why this priority**: The acceptance requires descriptions checked against the catalogue.

**Independent Test**: The check reads the catalogue file from the source tree and compares it with the palette built in
each shell.

**Acceptance Scenarios**:

1. **Given** the shipped catalogue, **When** the check runs in both shells, **Then** it reports 0 missing commands and 0
   description differences.
2. **Given** a catalogue item with a changed help text, **When** the check compares, **Then** it reports the difference.

### Edge Cases

- A query that matches nothing shows "No command matches ..." and Enter does nothing.
- A command that exists in the catalogue but not in the running shell (shell-specific) is not required in that shell.
- Retired catalogue items (home "retire") are not required; if their action still exists it may be listed.
- A live command with no catalogue item is still listed (no description) so nothing becomes unreachable; the drift
  check reports it as uncatalogued (informational, the MG-584 checker owns catalogue coverage).
- A panel item that covers a "show panel" command is listed once, as "Open panel:", and counts as reaching that command.
- Dialog items that are transient confirmations or file pickers (message boxes, file and input dialogs) are not entries.
- The catalogue resource cannot be read: the palette still lists live commands, with the status line saying
  descriptions are unavailable; the drift check fails.
- The palette never lists itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Ctrl+K (Tools > Command palette) opens the palette in both the Studio 2.0 and classic shells.
- **FR-002**: Entries are built at open time from the window's live commands plus the catalogue; no hand-kept list of
  commands, panels, settings or descriptions exists outside the catalogue.
- **FR-003**: Every inventory command of the running shell (each catalogue action item, and each action covered by
  another item, excluding retired ones) is reachable from exactly one palette entry that runs it.
- **FR-004**: Every entry shows a category prefix (the command's menu, "Open panel" or "Settings"), its name, its
  one-line description and its keyboard path when it has one.
- **FR-005**: An entry's description is the catalogue help text of its item (or of the item covering it), verbatim.
- **FR-006**: Every catalogued panel (dock, dock tab, panel) of the running shell has one entry that shows and focuses
  it through a replaceable panel-opening route: an "Open panel:" entry, or a "Settings:" entry when the panel is homed in
  a settings section (for example AI setup).
- **FR-007**: Every catalogue item homed in a settings section (except transient dialogs) has one "Settings:" entry that
  passes the section and item to a replaceable settings route; the default route opens today's dialog, command or panel.
  A settings-homed command is listed only as its "Settings:" entry, which counts as reaching it.
- **FR-008**: Matching is fuzzy: name, description words, music-word aliases, category and in-order letters; available
  entries rank before unavailable ones; ordering is deterministic.
- **FR-009**: Unavailable entries stay listed, visibly and audibly marked with the reason; choosing one never runs it.
- **FR-010**: Full keyboard operation: type, Up/Down/PageUp/PageDown/Home/End, Enter, Escape; focus returns on close.
- **FR-011**: Screen readers get the palette name, the field name, the result list name and each entry's spoken text
  (category, name, description, keys, unavailable reason).
- **FR-012**: An automated check fails on any missing inventory command, panel or settings entry, or any description
  differing from the catalogue file in the source tree, in both shells.
- **FR-013**: Opening or searching the palette stores nothing, contacts nothing and changes no song state; only running
  an entry acts, through the same path as its menu item.

### Non-functional requirements

- **NFR-001**: The core search stays Qt-free and network-free (mg_core).
- **NFR-002**: The existing MG-401 behaviour (aliases, ranking classes, unavailable reasons, dispatch source "search")
  is preserved; existing tests keep passing.
- **NFR-003**: Descriptions fit the catalogue limit of 200 characters (enforced by MG-584's checker).

### Non-goals

- Building the Settings window (MG-601) or the Panels tab (MG-597); usage history or ranking by use; new commands.
- Panel help lines and empty states (MG-599).

### Key Entities

- **Catalogue item**: id, kind, shells, name, help (description), keys, home (type, target), panels group, covers.
- **Palette entry**: kind (command, panel, setting), category, name, description, keyboard path, catalogue id,
  covered command ids, availability and reason, settings section.
- **Routes**: panel-opening route (catalogue id to shown panel) and settings route (section and item to opened place).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of inventory commands of each shell are reachable from the palette (check reports 0 missing).
- **SC-002**: 0 entries whose description differs from the catalogue.
- **SC-003**: 100% of catalogued panels and settings of each shell have an entry.
- **SC-004**: Every palette journey (open, search, move, run, cancel) completes with the keyboard alone.
- **SC-005**: Unavailable entries: 100% show a non-empty reason; 0 run when chosen.

## Assumptions

- Description = catalogue `help` text (user-facing, at most 200 characters, no internal ids); `purpose` contains feature
  ids and is for maintainers.
- The catalogue is embedded in the application as a resource built from docs/round4/ux/ia-catalogue.json; the drift
  check additionally reads the file from the source tree so a stale build is caught.
- Settings sections are the catalogue's five (AI, Audio and MIDI, Appearance, Keyboard, Advanced).
- No research source is needed beyond the MG-583/MG-584 decisions already registered; no new source IDs are used.
