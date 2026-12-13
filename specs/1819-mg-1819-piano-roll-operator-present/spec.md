# Feature Specification: The piano roll's guide and drum keys appear in the keyboard lists

**Feature Branch**: `feat/b1000-studio-edit-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1819 (ledger AC-1): "The Keyboard shortcuts dialog lists the three piano-roll keys K (scale guide), J (chord guide)
and Ctrl+Shift+D (pitch view for percussion tracks), each with its action name. Test gui.keymap_lists_roll_keys [fail: The roll
handles K, J and Ctrl+Shift+D in its key handler but the dialog does not list them.]"

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Does the shortcuts dialog list all fixed piano roll keys or only the three asked for? → A: The dialog shows every fixed key that the Keyboard reference lists (the piano roll rows and the focus rows), so K, J and Ctrl+Shift+D appear in both; the roll keys that neither list has (F, G, Ctrl+L, Ctrl+Shift+L) are an open point
- Q: Can the person change K, J or Ctrl+Shift+D? → A: No; they are fixed keys of the piano roll, and Assign and Clear say so
- Q: Where are the rows placed? → A: After the changeable commands, so existing rows keep their places

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find the guide keys without reading the code (Priority: P1)

A person who works with the keyboard opens Tools > Keyboard shortcuts to learn what the piano roll can do. Today the roll
reacts to K, J and Ctrl+Shift+D, but no list in the studio names them.

**Why this priority**: a key nobody can find is a key nobody uses; the scale and chord guides are only reachable this way.

**Independent Test**: open the dialog and look for the three keys with their action names.

**Acceptance Scenarios**:

1. **Given** the studio window, **When** the person opens Tools > Keyboard shortcuts, **Then** the list shows K with
   "Scale guide on or off", J with "Chord guide on or off" and Ctrl+Shift+D with "Pitch view or drum lanes for percussion
   tracks", each with the scope "Piano roll (fixed key)".
2. **Given** one of these rows is selected, **When** the person presses Assign or Clear, **Then** nothing changes and the
   status line says that piano roll keys are fixed.
3. **Given** Help > Keyboard reference (F1), **When** the person searches "guide", **Then** the two guide rows are shown.

### Edge Cases

- Searching the reference for "drum" finds the Ctrl+Shift+D row.
- The piano roll rows come after the changeable commands, so the existing rows keep their places.
- Reset all does not touch the fixed rows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Keyboard shortcuts dialog MUST list K, J and Ctrl+Shift+D with the action names of scenario 1.
- **FR-006**: The dialog MUST show every fixed row of the Keyboard reference (piano roll and focus), each with the scope
  "Piano roll (fixed key)" or "Focus (fixed key)".
- **FR-002**: These rows MUST NOT be changeable; Assign and Clear on them MUST change nothing and say so.
- **FR-003**: The Keyboard reference (F1) and the "Layered piano roll" table of the keyboard document MUST list the same three
  rows, so the reference and the document stay equal.
- **FR-004**: The keys themselves MUST behave as before.
- **FR-005**: A test MUST fail when one of the three rows is missing from the dialog.

### Key Entities

- **Fixed piano roll key**: an action name and its keys, handled by the piano roll itself and not changeable.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 3 keys are listed with their action names in the dialog and in the reference.
- **SC-002**: 0 changeable bindings change when Assign, Clear or Reset all is used on a fixed row.

## Assumptions

- The other piano roll keys (F, G, Ctrl+L, Ctrl+Shift+L) are also missing from the lists. They are outside this item and are
  reported as an open point.
- Key names use the same written form as the other piano roll rows (for example "Ctrl+Shift+D").
