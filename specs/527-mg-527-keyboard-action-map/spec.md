# Feature Specification: MG-527 Keyboard action map

**Feature Branch**: `527-mg-527-keyboard-action-map`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-527 Keyboard action map: Define conventional shortcuts, scope conflicts and editable bindings. Acceptance: Every critical action reachable without mouse; conflict detection. Known conflicts to fix: Tools vs Transport menus both Alt+T; Generators panel Alt+E shortcut shadows the Edit menu mnemonic; 12 of 14 docks have no menu entry to reopen them."

**Dependency and divergence**: The sequencing predecessor MG-526 (and the whole MG-512..MG-526 playback phase) is pending. MG-527..MG-529 are moved ahead by the lead because they apply to the current studio window and every rule they define is carried into the new shell (MG-392+). Another agent is changing playback, instrument preview and mixer code at the same time; this feature does not change playback behaviour, only the keyboard wiring of the existing Transport actions.

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (owner rule: work autonomously). None of them is an owner approval; there are no owner blockers.

- Q: Which menu keeps Alt+T, Tools or Transport? → A: Tools keeps Alt+T (Windows convention); Transport becomes "Tra&nsport" (Alt+N), which is free in the menu bar and in every panel.
- Q: Which key replaces the Generators panel's Alt+E export shortcut? → A: Alt+X ("E&xport"), which shadows no menu access key and no other Generators shortcut.
- Q: Where are customized bindings stored and what happens on bad data? → A: In the per-user studio settings file, group `keymap/`, one portable key text per changed command id (overrides only). Unknown ids, unparsable text, reserved keys and conflicting entries are skipped at start, listed in the status bar message and the shortcuts dialog, and defaults stay in force. Bindings are user preferences, never song/workspace data.
- Q: Is a conflicting assignment refused or does it steal the key from the other command? → A: Refused, with the other command named; the user clears the other command first. No silent reassignment.
- Q: How is "reachable without mouse" demonstrated? → A: An automated offscreen test computes every critical command's keyboard path from the live window, then drives each access-key path or shortcut with simulated key events (or verifies the menu chain for commands that open modal dialogs) and asserts the command fired; plus every panel is closed and reopened via View > Panels. The inventory (MG-302) shows 0 duplicate access keys, 0 shadowing shortcuts and 0 panels without a menu command. This is automation, not user research.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Reach every critical command from the keyboard (Priority: P1)

A musician who cannot or prefers not to use a mouse opens the studio and reaches every menu command, and reopens any closed panel, using only the keyboard: either a shortcut or an unambiguous Alt-letter path through the menus.

**Why this priority**: Keyboard operability (WCAG 2.1.1, checklist A11Y-06/A11Y-08 of MG-308) is the base for all later accessibility features. Today two top-level menus share Alt+T, so Alt+T is ambiguous, and 12 of the 14 panels cannot be reopened at all once closed (MG-302 gap G1).

**Independent Test**: For each critical action, compute its keyboard path from the live window and execute it with simulated key presses only; the action fires. Close each panel and reopen it from the keyboard.

**Acceptance Scenarios**:

1. **Given** the studio window, **When** the top-level menus are listed, **Then** each has a distinct Alt-letter (no duplicate access key in the menu bar), and within each menu every command has a distinct access key.
2. **Given** any of the 14 panels is closed, **When** the user presses View > Panels > the panel's access key, **Then** the panel is shown, brought to the front of its tab group and keyboard focus moves into it.
3. **Given** every command declared critical, **When** its keyboard path is evaluated, **Then** it has a shortcut or a unique access-key path (100% of critical commands).

---

### User Story 2 - Detect and prevent shortcut conflicts (Priority: P1)

The studio knows every keyboard binding with its scope (whole window or one panel) and reports conflicts: the same key bound twice in overlapping scopes, a panel shortcut that shadows a menu access key, duplicate access keys in the menu bar or within one menu.

**Why this priority**: The acceptance names conflict detection. Hidden conflicts silently break keyboard paths (the Generators panel's Alt+E makes the Edit menu unreachable while that panel has focus).

**Independent Test**: The default bindings report zero conflicts. Planting each conflict kind in a test map reports exactly that conflict with the ids involved.

**Acceptance Scenarios**:

1. **Given** the default bindings, **When** conflicts are computed, **Then** none are reported.
2. **Given** a panel shortcut Alt+E and an Edit menu with access key E, **When** conflicts are computed, **Then** a "shadows menu access key" conflict names both.
3. **Given** two window-wide actions with the same key, **When** conflicts are computed, **Then** a duplicate conflict names both; two panel shortcuts in different panels with the same key are not a conflict.

---

### User Story 3 - Edit bindings safely (Priority: P2)

The musician opens Tools > Keyboard shortcuts, sees every bound command with its scope, current key and keyboard path, assigns a new key, clears one, or resets all to defaults. A key that would conflict, or that is reserved by the system or for focus movement, is refused with a message naming the reason and the other command; nothing changes. Changes persist for this user and are reapplied at the next start.

**Why this priority**: WCAG 2.1.4 allows single-key shortcuts only when they can be remapped or turned off (Space and period are window-wide today). Editable bindings satisfy that and let users resolve personal conflicts with assistive software.

**Independent Test**: Rebind Play to a free key: it works, survives a restart of the window with the same settings file. Try to rebind Stop to Ctrl+S: refused, naming Save. Try Tab: refused as reserved. Corrupt stored binding: ignored, default used, reported.

**Acceptance Scenarios**:

1. **Given** the shortcuts dialog, **When** the user assigns an unused key to a command, **Then** the command responds to the new key and no longer to the old one, and the change is saved.
2. **Given** a key already used in an overlapping scope or equal to Alt plus a menu access key, **When** it is assigned, **Then** it is refused with a text message naming the reason and the other command, and bindings are unchanged.
3. **Given** a reserved key (Tab, Shift+Tab, Esc, F10, Alt+F4, F6, Shift+F6), **When** it is assigned, **Then** it is refused.
4. **Given** stored bindings that are invalid or conflicting, **When** the window starts, **Then** those entries are ignored, defaults stay in force and the skipped ids are reported; the window still opens.
5. **Given** customized bindings, **When** the user chooses Reset all, **Then** every command returns to its default key and the stored overrides are removed.

### Edge Cases

- A command bound to no key (cleared) stays reachable through its menu access-key path; clearing is always allowed.
- A stored binding for a command that no longer exists is ignored (forward and backward compatibility).
- Space typed into a text field must keep typing a space (focused text input consumes it; existing Qt behaviour, unchanged).
- Panels that are tabbed behind another panel are brought to the front when reopened from the menu.
- Panel-scoped shortcuts work only while focus is inside that panel; the same key in two different panels is allowed.
- The piano roll's note creation and selection without a pointer are not part of this feature (owned by MG-530); they are listed as a documented exception, not claimed as reachable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST keep a single keyboard action map listing every keyboard-bound command with a stable id, label, scope (window or a named panel), default key, current key and whether it is critical.
- **FR-002**: Every top-level menu MUST have a distinct access key; every command and submenu inside a menu MUST have an access key that is distinct within that menu.
- **FR-003**: The Tools/Transport Alt+T conflict MUST be resolved (Tools keeps Alt+T by Windows convention; Transport moves to Alt+N), and the Generators panel's export shortcut MUST move off Alt+E to a key that shadows no menu access key.
- **FR-004**: A View > Panels submenu MUST offer one command per panel without one today (12 commands); each shows the panel, raises it within its tab group and moves keyboard focus into it. The two existing reopen commands (Instrument preview, Composer workbench) are kept unchanged in place.
- **FR-005**: The map MUST compute conflicts of four kinds: duplicate key in overlapping scopes; panel key shadowing a menu-bar access key; duplicate access key in the menu bar; duplicate access key within one menu. Default bindings MUST produce zero conflicts.
- **FR-006**: The map MUST compute a keyboard path for each command (its key, else its access-key chain such as "Alt+V, P, T") and report critical commands without any path.
- **FR-007**: Users MUST be able to assign, clear and reset bindings in a Keyboard shortcuts dialog reachable from the Tools menu by keyboard. Assignments that conflict, are reserved, or name an unknown command MUST be refused with a text reason and MUST NOT change any binding.
- **FR-008**: Customized bindings MUST be stored per user in the studio settings (only the overrides, as portable key text) and reapplied at start; invalid or conflicting stored entries MUST be skipped and reported without blocking start.
- **FR-009**: Conventional defaults MUST be kept (New Ctrl+N, Open Ctrl+O, Save Ctrl+S, Undo Ctrl+Z, Redo Ctrl+Y, Compose Ctrl+G, Regenerate Ctrl+R, Play/Pause Space, Stop period) and Quit MUST gain Ctrl+Q in addition to the platform window close.
- **FR-010**: Track switching MUST be possible from the keyboard: activating a row of the track list with Enter selects that track for the piano roll.
- **FR-011**: The default bindings, scopes and keyboard paths MUST be documented in a reference table that an automated test compares with the live map.

### Non-functional requirements

- **NFR-001**: No network use, no song data change: the map and dialog touch only per-user settings.
- **NFR-002**: Qt-free core untouched; keyboard code lives in the GUI layer only.
- **NFR-003**: The MG-302 inventory and the MG-309 capability map stay consistent (regenerated inventory, new commands mapped).

### Key Entities

- **Key binding**: command id, label, scope, default key, current key, critical flag, owning object.
- **Conflict**: kind, key, the ids involved, human-readable reason.
- **Binding override**: command id and portable key text stored in per-user settings.

### Non-goals

- Piano-roll note editing by keyboard (MG-530), focus order (MG-528), accessible names (MG-529), command search, chords of more than one key, multiple keys per command.
- Workspace (song) storage of bindings: bindings are user preferences, not song data.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of critical commands have a keyboard path; 14 of 14 panels can be reopened from the keyboard (baseline 2 of 14).
- **SC-002**: 0 conflicts in the default bindings (baseline: 1 duplicate menu access key, 1 shadowing panel key).
- **SC-003**: 100% of planted conflicts (4 kinds) are detected and 100% of conflicting or reserved assignments are refused with a reason.
- **SC-004**: A customized binding survives a restart in 100% of test runs; corrupt stored data never prevents the window from opening.

## Assumptions

- Windows conventions: Tools keeps Alt+T; F6/Shift+F6 are reserved for pane cycling (MG-528); F10 activates the menu bar; Alt+F4 closes the window.
- One key per command; clearing is allowed because menu access keys remain.
- "Critical" means every menu command plus panel reopen commands; panel-local shortcuts are conveniences.
- Research basis: MG-308 checklist (S335-S338) plus Windows and Qt keyboard documentation recorded as S490+.
