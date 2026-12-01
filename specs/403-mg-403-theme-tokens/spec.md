# Feature Specification: MG-403 Theme tokens

**Feature Branch**: `worktree-agent-af76bc302c08bd6af` (spec directory `403-mg-403-theme-tokens`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-403 Theme tokens: Implement light/dark/high contrast styles, semantic icons and stable track palettes. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Contrast and color redundancy tests; no copied DAW artwork. Preserve existing functionality and approved Round 3 decisions."

**Context**: MG-312 defined design tokens (colours per theme, status words with icons, 16 original icon drawings,
track palette); MG-410 built the track palette in the core; MG-533 applies token palettes when View > Light theme,
Dark theme or High contrast is chosen and audits the contrast. Found while preparing this feature (MG-402 real-host
renders): the saved theme is never applied at start (the window opens in the operating system's colours, so on a
Windows host in dark mode the menus and header are dark while the canvases stay light), the Studio 2.0 views (layered
roll, arrangement timelines, track manager, lanes) do not follow a theme change, and no icon is used anywhere.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which theme applies when nothing was chosen yet? → A: Follow system theme (new default, View > Follow system theme);
  an existing saved choice (light, dark, high-contrast) is kept. Before this feature no theme was applied at start,
  so the window simply showed the system colours.
- Q: How is the Windows setting read? → A: Dark or light from the toolkit's colour-scheme hint; high contrast from the
  Windows high-contrast flag; both re-read when the system reports a change; no registry writes, no network.
- Q: Where do icons appear in this feature? → A: The transport buttons (Play, Stop, Loop; Pause shows the Play icon
  state as text "Pause") and the save-state word of the project header (saved, saving, not saved, save failed); every
  other status word keeps its MG-532 text and pattern cues and can take its icon later. Each use keeps its text.
- Q: What counts as "copied DAW artwork"? → A: Any image, icon or glyph not drawn for this project. The check: the
  studio sources contain no image files, and the icons drawn are exactly the 16 embedded MG-312 drawings, each titled
  as a MidiGenesis original.
- Q: What contrast target applies to icons? → A: 3:1 (non-text) against the button or header background in all three
  themes, measured on the live palette colours used to draw them; status text keeps 4.5:1.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One consistent theme everywhere (Priority: P1)

The musician picks Light, Dark, High contrast or "Follow system theme"; every part of the studio - menus, header, panels,
the layered roll, timelines, lanes, track manager - uses that theme at once and again after a restart.

**Independent Test**: For each theme, every view reports the theme's token colours; restart keeps the choice; "Match
Windows" maps the system's dark / high-contrast setting to the matching theme.

### User Story 2 - Semantic icons that never carry meaning alone (Priority: P1)

Transport buttons and status words show the project's original icons next to their text, sharp at 100-200% and in
the theme's colour, so state is readable by shape, word and colour together.

**Independent Test**: Each icon use has both an icon and a text or spoken name; each icon's colour meets 3:1 against
its background in every theme; icons are distinct in shape.

### User Story 3 - Stable track colours (Priority: P2)

A track keeps its colour, pattern and number in every view and theme, whatever its position, after reordering,
adding or removing other tracks, and after reopening.

**Independent Test**: For songs whose tracks are reordered, added and removed, each track's colour index, pattern and
label are equal in the roll, timeline and track manager and equal to the stable-ID rule.

### Edge Cases

- Saved theme unknown or damaged: "Follow system theme" is used and nothing else changes.
- The system switches dark/light while "Follow system theme" is chosen: the studio follows; an explicit choice does not.
- A custom track colour failing contrast in the current theme: the palette colour is shown (MG-410 rule), named.
- Icon file damaged or using unsupported drawing: the build check fails; the control keeps its text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer Light, Dark, High contrast and Follow system theme (default) themes from View, apply the
  saved choice at start, and save the choice per user.
- **FR-002**: Every palette-driven studio widget (both shells) and the Studio 2.0 token canvases (layered roll and its
  lanes, arrangement timelines, track manager, classic track panel) MUST take their colours from the current theme's
  tokens at once on a change. The classic single-track roll keeps its own colours (unchanged by this feature).
- **FR-003**: Follow system theme MUST map the system high-contrast setting to High contrast, else the system dark setting to
  Dark, else Light, and follow system changes while chosen.
- **FR-004**: The studio MUST use only the 16 original MG-312 icons (no other artwork); the Studio 2.0 transport
  buttons (Play, Stop, Loop) and the header save state (saved, saving, not saved, save failed) show their icon next to
  their text.
- **FR-005**: Icons MUST be drawn as vectors in the theme's text colour at the display scale (no image files).
- **FR-006**: Every icon colour MUST meet 3:1 and every status text 4.5:1 against its background in every theme.
- **FR-007**: Track colour, pattern and label MUST follow the stable track ID in every view and theme.

### Non-Goals

- New artwork beyond the 16 MG-312 icons; user-defined themes; following per-app accent colours.

### Key Entities

- **Theme choice**: light, dark, high-contrast or system (Follow system theme); resolved theme = choice, or for system the
  mapping of the system's high-contrast and dark settings.
- **Semantic icon**: token id, meaning text, original drawing (16x16 grid), uses (control, status word).

### Data ownership

The theme choice is a per-user view preference; never in a song or export. Track colours derive from stable IDs and
optional per-user custom colours (MG-410), never from track order.

## Success Criteria *(mandatory)*

- **SC-001**: 4 theme choices x all views: 0 views showing colours of another theme.
- **SC-002**: 16/16 icons parsed from the original files, 120/120 icon pairs distinct, 0 icon uses without text.
- **SC-003**: 0 contrast failures for icon and status colours in 3 themes.
- **SC-004**: 0 track style differences between views across 200 random reorder/add/remove sequences.
- **SC-005**: Existing contrast, non-colour cue and palette tests pass unchanged.

## Assumptions

- The token colours of MG-312/MG-533 are the only colour source; this feature applies them, it does not change them.
- "No copied DAW artwork" is checked by construction: the only icons are the 16 MG-312 originals (embedded and
  identified by their original-icon title) and the source tree holds no other image files for the studio.
- Contrast is checked as design targets (WCAG 2.2 ratios), not as a conformance claim.
