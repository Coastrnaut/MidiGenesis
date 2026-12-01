# Feature Specification: MG-538 Shortcut help

**Feature Branch**: `538-mg-538-shortcut-help`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-538 Shortcut help: Searchable keyboard reference and context hints. Acceptance: Actions match actual mappings and locale."

**Context**: The keyboard action map (MG-527) lets people change keys (Tools > Keyboard shortcuts), and docs/round3/ux/keyboard.md documents them, but inside the studio there is no place to look up a key, and menu items and tool buttons do not say their key in their hint. The layered roll's note keys (MG-530) are documented only in keyboard.md.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults; no owner blocker.

- Q: Where does the reference open, and with which key? → A: Help > Keyboard reference, F1 (the Windows help key; it is free in the studio and not reserved by MG-527), non-modal so the person can keep it open while working; Esc or Close closes it.
- Q: Which rows does it show? → A: Every binding of the live action map (window and panel commands, with user overrides), then the fixed widget keys: the layered roll's note keys (same text as keyboard.md) and the focus keys (Tab, Shift+Tab, F10, Alt+F4).
- Q: What does "locale" mean for keys? → A: Keys are shown in the platform's native names, translated with the application's Qt translation (for example "Strg+S" with the German Qt translation), not the stored portable text. Fixed widget keys are documentation text and stay English.
- Q: What are context hints? → A: Each command's tooltip says its current key ("Save (Ctrl+S)") and follows remapping and clearing at once; custom tooltips are left alone.
- Q: How does searching work? → A: Case-insensitive; every word must appear in the section, command, keys or menu path; a count says how many rows are shown.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Look up a key (Priority: P1)

The person presses F1, types "save" and sees Save with its key and menu path; typing "ctrl+d" shows the commands bound to Ctrl+D, including the roll's duplicate key. Focus stays in the reference until they close it.

**Why this priority**: Without a reference, keys must be memorised or looked up outside the program.

**Independent Test**: The reference has one row per live binding plus the fixed rows; filtering for a word shows only matching rows; the count text matches.

**Acceptance Scenarios**:

1. **Given** default keys, **When** the reference opens, **Then** each binding's row shows its current key in native text and its access path.
2. **Given** the query "zzzz", **When** applied, **Then** 0 rows are shown and the count says so.

---

### User Story 2 - The reference and hints follow changes (Priority: P1)

After the person assigns Ctrl+Shift+F12 to Help > About, the open reference and the About tooltip show the new key; after clearing it, the tooltip is the plain name.

**Independent Test**: Assign and clear through the action map; the reference row and the tooltip update without reopening.

---

### User Story 3 - Keys in the person's language (Priority: P2)

With the German Qt translation loaded, Save shows "Strg+S" in the reference and tooltip.

**Independent Test**: Load the shipped qtbase German translation; the Save row's keys equal the native text, which contains "Strg".

### Edge Cases

- A binding without a key shows "none" and its access path.
- Panel shortcuts are listed in a "Panel" section.
- A command whose tooltip was customised keeps its tooltip.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Help > Keyboard reference (F1) MUST open a non-modal, searchable reference with a row per live binding and the fixed widget keys.
- **FR-002**: Each binding row MUST show the current key (overrides included) in native, translated key names and its access path; rows MUST update when bindings change.
- **FR-003**: Search MUST match all words case-insensitively across section, command, keys and path, and a count MUST state shown and total rows.
- **FR-004**: Every command with a key MUST show "<name> (<key>)" as its tooltip, updated on remap and clear; customised tooltips stay unchanged.
- **FR-005**: The fixed roll rows MUST equal the "Layered piano roll" table in the keyboard reference document.

### Non-functional requirements

- **NFR-001**: GUI only; reads the map, never changes bindings.
- **NFR-002**: Keyboard map, naming scan, focus traversal and inventory tests stay green; the new action appears in the keyboard reference document.

### Key Entities

- **Reference row**: section, command, keys, menu path, binding id.

### Non-goals

- Editing keys in the reference (Tools > Keyboard shortcuts does that); printing; translations of the fixed rows.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of live bindings appear exactly once with their current key.
- **SC-002**: After a remap, 0 stale keys in the open reference and tooltips.
- **SC-003**: With the German translation, 100% of binding keys equal the translated native text.

## Assumptions

- The Qt kit ships qtbase translations (German used in the test); other languages behave the same way through Qt.
