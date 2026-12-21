# Feature Specification: No page control takes an Alt letter of the menu bar (MG-3837)

**Feature Branch**: `feat/g-guard-default`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3837: "The access letters of the page controls and docks in the main window. A field that uses the Alt letter of a
menu makes the key ambiguous, and then the menu does not open from the keyboard. Known: Harmony, Notes and Shorten to bars in the
section edit panel use H, N and T, the letters of Help, Transport and Tools." Predecessor: MG-2966.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Are the texts changed one by one, or is there one rule for the window? → A: One rule. There are several hundred texts and any new
  one could take a menu letter again; the rule reads the letters from the menu bar and covers later texts.
- Q: Does a control get another letter instead? → A: No. Free letters are few and a second clash would follow; Tab, F6 and the menus reach it.
- Q: Do dialogs follow the rule? → A: No. A dialog has no menu bar, so its letters are unambiguous there.
- Q: Which key replaces Alt+G in the candidate browser? → A: Alt+D; it is no menu letter and no other control of that panel uses it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The menus always open from the keyboard (Priority: P1)

A musician who works without a mouse presses Alt and the underlined letter of a menu. The menu opens, whatever page or panel is shown.

**Why this priority**: the menu bar is the one place from which every command is reached by keyboard.

**Independent Test**: on each page and with each dock shown, press Alt with each menu letter and see that menu open.

**Acceptance Scenarios**:

1. **Given** any page of the studio with a song open, **When** Alt and a letter of the menu bar are pressed, **Then** that menu opens at
   the first press.
2. **Given** any dock is shown, **When** the same keys are pressed, **Then** the same menus open.
3. **Given** a page field is given the letter of the View menu (planted), **When** the test runs, **Then** it fails and names the field.

### User Story 2 - A field without its letter stays usable (Priority: P1)

A field whose letter belongs to a menu loses that letter only. The musician still reaches it with Tab, and a screen reader still says its name.

**Why this priority**: taking a letter away must not make a control harder to reach.

**Independent Test**: check Tab order and spoken name of the fields that lost a letter.

**Acceptance Scenarios**:

1. **Given** the section edit panel, **When** the musician tabs through the page, **Then** Harmony, Notes and Shorten to bars are
   reached and are spoken with these names.
2. **Given** a label loses its field (planted), **When** the test runs, **Then** it fails.

### Edge Cases

- A letter that is no menu letter stays with its control.
- A text that changes while the window is open does not take a menu letter either.
- A dialog has its own window and no menu bar: its letters stay as they are.
- A floating dock belongs to the main window: its controls take no menu letter.
- A button whose own shortcut was set apart from its text keeps that shortcut.
- A panel shortcut (not an underlined letter) that equals a menu letter hides the menu while the panel has the focus: it needs another key.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In the main window and its docks, docked or floating, no control MUST have an access letter that a menu of the menu bar uses.
- **FR-002**: The menu letters MUST be read from the menu bar itself, so a renamed or translated menu is covered without a list.
- **FR-003**: A control MUST lose only the letter: its text, its field, its spoken name, its place in the Tab order and any other
  shortcut stay.
- **FR-004**: Controls in dialogs MUST keep their letters.
- **FR-005**: The rule MUST hold for texts set after the window was shown, at the latest when a menu letter is pressed.
- **FR-006**: The candidate browser's shortcut to generate candidates MUST be Alt+D instead of Alt+G; its text and the
  lists that name it MUST show the new key.
- **FR-007**: `gui.menu_letters_free` MUST press every menu letter on every page and with every dock shown, and MUST check the Tab
  order and spoken names of the three known fields.

### Key Entities

- **Menu letter**: the underlined letter of a menu in the menu bar, pressed with Alt.
- **Access letter**: the underlined letter in the text of a control or of its label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the menu letters open their menu at the first press on every page and with every dock shown.
- **SC-002**: 3 of 3 known fields are reached with Tab and spoken with their label's words.
- **SC-003**: Both planted faults make the test fail.

## Assumptions

- On macOS underlined letters do not exist; the letter part of the test is for Windows and Linux.
- A control that loses its letter gets no replacement letter: Tab, F6 and the menus reach it, and free letters are few.
