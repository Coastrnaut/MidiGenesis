# Feature Specification: MG-529 Accessible naming

**Feature Branch**: `529-mg-529-accessible-naming`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-529 Accessible naming: Label buttons, track colors, toggles, role statuses, table headings and dialogs. Acceptance: Widget-tree scan and actionable names."

**Dependency and divergence**: The predecessor MG-528 (focus traversal) is done in this branch. MG-512..MG-526 are pending. The lead moved MG-527..MG-529 ahead because they apply to the current studio window and its dialogs, and the same rules apply to the Studio 2.0 shell. Track colours come from the MG-410 track palette merged on main. A concurrent agent owns the playback, instrument-preview and mixer files, so this feature does not edit them. Defects found in those files are reported for that owner and are not fixed here.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults. None is an owner approval, and there are no owner blockers.

- Q: Which name counts as "spoken"? → A: The name Qt exposes through its accessibility interface for the widget. That is the explicit accessible name, or otherwise Qt's fallback: button text, label buddy or tooltip, depending on the type. The scan reads this name instead of the widget property, so it judges what assistive technology receives through UI Automation.
- Q: Which controls are "actionable"? → A: Buttons, check boxes, radio buttons, combo boxes, line and text edits, spin boxes, sliders, item views, tab bars, checkable group boxes and the studio's custom focusable widgets. Labels are judged only by the hidden-status rule. Internals of compound widgets and scroll bars are excluded.
- Q: How is a duplicate defined? → A: The same case-insensitive name on two visible, enabled buttons that share the closest dock or dialog ancestor. Buttons in different panels may share a name, because the panel name gives the context.
- Q: How are colour words formed? → A: An approximate hue family (red, orange, yellow, green, teal, cyan, blue, purple, fuchsia, pink, brown, grey) plus "light" or "dark" from lightness. The words are computed in the Qt-free core from the palette colour of the active theme. Nothing is persisted.
- Q: What happens to defects in files this feature must not edit? → A: The test lists them in an explicit exclusion table, with the owning feature and the reason. Each excluded defect still has to be present, so an exclusion cannot hide anything once it is fixed, and the evidence reports them. A Narrator run belongs to MG-540.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every control says what it does (Priority: P1)

A screen-reader user moves through the studio and its dialogs. Every button, toggle, field, list, table and custom canvas announces a short name that says what it is or what it does. No control is unnamed. No control is named only by a symbol or a single letter. No name repeats the control type ("button button"). Two buttons in the same panel never share a name, so the user can tell them apart.

**Why this priority**: An unnamed or ambiguous control cannot be used without sight (WCAG 1.1.1, 4.1.2; checklist A11Y-01, A11Y-16).

**Independent Test**: A widget-tree scan of the window (every tabbed panel raised in turn) and of the studio dialogs reports 0 defects. Planting an unnamed icon button, a duplicate name or a status label whose name hides its text in a test widget is reported.

**Acceptance Scenarios**:

1. **Given** the studio with a song loaded, **When** the scan runs over the window and the wizard, extensions, shortcuts and consent dialogs, **Then** every actionable control has a name of at least 2 characters containing a letter, and no name ends with its control type.
2. **Given** a panel with several buttons, **When** names are compared, **Then** no two visible buttons in the same panel or dialog share a name.
3. **Given** a toggle (check box, checkable button or checkable group), **When** it is inspected, **Then** its name describes the setting and its on/off state is exposed as a state, not only drawn.

---

### User Story 2 - Statuses and track identity are spoken, not just shown (Priority: P1)

Status texts, such as the session status, the role order and the provider state, are read with their current content and not replaced by a fixed caption. In the track list, each track announces its number, name, colour and pattern in words, its role, and whether it is muted, soloed or locked. Its colour also appears as a swatch, so track identity never depends on colour alone.

**Why this priority**: Today a fixed accessible name such as "Session status" hides the live text from screen readers. Track colours from the MG-410 palette are not yet shown in the track list, and colours have no words.

**Independent Test**: Change a status. The status control's spoken name contains the new text. Load a song. Each track row's spoken text contains its number, name, colour words, pattern, role and states, and changes when the user mutes the track or switches the theme.

**Acceptance Scenarios**:

1. **Given** a status label with a caption, **When** its text changes, **Then** the spoken name contains the current text, and the caption is still available as the description.
2. **Given** track 3 "Bass" in the dark theme, **When** its row is inspected, **Then** the spoken text reads like "Track 3, Bass, colour light purple, diagonal pattern, role bass, muted". The colour words come from the actual palette colour of the current theme.
3. **Given** the theme changes, **When** the row is inspected again, **Then** the colour words follow the new theme's colour.

---

### User Story 3 - Tables and dialogs are labelled (Priority: P2)

Every table and list has a name, and every column has a heading. Every dialog has a title and a name.

**Why this priority**: Table structure and dialog identity are WCAG 1.3.1 and 4.1.2 (A11Y-02).

**Independent Test**: The scan checks every item view in the window and the dialogs. Each has a name and a non-empty heading for every visible column. Each dialog has a non-empty title and name.

### Edge Cases

- Controls hidden behind a tab are scanned after their tab is raised. Disabled controls are scanned too, because screen readers still announce them.
- Widgets internal to compound controls (the spin box line edit, the scroll bars, the table corner button) are covered by their parent, except the corner button, which keeps its existing name (MG-142).
- Status labels with empty text are not actionable and are not scanned until they have text.
- Colour words are approximate (hue family plus light or dark). The track number label and the pattern remain the exact identity cues.
- Defects in files owned by the concurrent playback work (instrument preview) are reported for that owner, recorded in the evidence and excluded by name from the gate rather than silently ignored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reusable scan MUST walk a widget tree and report every actionable control whose spoken name is missing, shorter than 2 characters, contains no letter, still contains a mnemonic marker, or ends with its control type.
- **FR-002**: The scan MUST report duplicate names among visible buttons within the same panel or dialog.
- **FR-003**: The scan MUST report item views without a name or with an empty heading for any visible column, dialogs without a title or name, and toggles that do not expose a checkable state.
- **FR-004**: The scan MUST report text labels whose fixed caption hides their current text. Status labels MUST present their live text as the name and their caption as the description.
- **FR-005**: The track list MUST show each track's palette colour as a swatch and announce number, name, colour words, pattern, role and mute, solo and lock states. It MUST update on song edits and theme changes.
- **FR-006**: A Qt-free function MUST give colour words for a palette colour, and a track description in words, so the same wording serves the Studio 2.0 roll later.
- **FR-007**: The studio accessibility smoke test MUST use the scan, and a new test MUST scan the window (each tabbed panel raised) and the studio dialogs with 0 defects.
- **FR-008**: The MG-302 inventory MUST record each control's spoken name and report the count of controls without an actionable name as a computed gap.

### Non-functional requirements

- **NFR-001**: No change to song data, playback or network. The colour wording lives in the Qt-free core, and the scan lives in the GUI layer.
- **NFR-002**: The inventory, the capability map and the glossary checks stay green.

### Key Entities

- **Naming defect**: control path, rule, current name, and the expected fix.
- **Track description**: number, name, colour words, pattern, role and states.

### Non-goals

- Accessible notes inside the piano roll (MG-530). Live announcements of status changes (MG-537). Narrator and Accessibility Insights runs (MG-540). Translating names into other languages.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 naming defects across all actionable controls of the window and the 4 studio dialogs, with the number of controls scanned reported. Exclusions are only those recorded for the concurrent playback owner.
- **SC-002**: 100% of track rows carry a description with all 6 parts (number, name, colour, pattern, role, states).
- **SC-003**: 100% of planted defect kinds (unnamed, symbol-only, role repeated, duplicate, hidden status, unheaded column, untitled dialog) are detected.
- **SC-004**: The inventory reports 0 controls without an actionable name.

## Assumptions

- The spoken name is the name exposed through Qt's accessibility interface, which falls back to the visible text. This is what the Windows UI Automation bridge reports. No Narrator session was run (MG-540).
- English names only. Localization follows the existing translation process.
