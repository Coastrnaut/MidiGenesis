# Feature Specification: Evaluation dock plots follow the studio theme (extends MG-276)

**Feature Branch**: `feat/r7-g060-evaluation`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-2797 (extends passed MG-276 evaluation visualization). Ledger AC-1: Evaluation dock plots render white in dark theme; theme the plots (source docs/lab/engineering/rounds/round3/ux/screenshots/dock-dockEvaluation-windows.png). Test backlog.r8_524.ac01."

MG-276 is passed and its spec folder is not edited. This feature is the rule-8 addition. The ledger's only acceptance item is
AC-1, tested by `backlog.r8_524.ac01`.

## Clarifications

### Session 2026-12-22

- Q: Which frame colour does the curve area use on a dark theme? → A: The theme's border colour (the palette's mid role); the light theme keeps today's grey frame.
- Q: Are the dark-theme colours fixed or derived from the palette? → A: Fixed: light ink #96C8FF for similarity 1, tension #FF7878, energy #6EDC8C; each is checked against the base colour (3:1 or more).
- Q: Does the heatmap colouring of the Self-similarity table change too? → A: No; only the Plot tab changes, the table cells keep today's colours (out of scope, recorded for a later id if wanted).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The plot matches a dark studio (Priority: P1)

A musician works with the studio in the dark theme. The evaluation dock's Plot tab (the self-similarity heatmap and the
tension and energy curves) today paints a white rectangle in the middle of the dark window. After this change the plot
paints the theme's own background, the heatmap shades run from that background towards a light colour, and both curves
stand out clearly against the background.

**Why this priority**: It is the whole ask. A white block in a dark window is glaring and hides the dark theme's purpose.

**Independent Test**: Render the plot of a fixed song with the dark theme and with the high-contrast theme: no background
pixel is white, the background equals the theme's base colour, and each curve colour has a contrast ratio of at least 3:1
against that background.

**Acceptance Scenarios**:

1. **Given** the dark theme and a song with notes, **When** the plot is drawn, **Then** the area outside the heatmap and
   curves is the theme's base colour, not white.
2. **Given** the dark theme, **When** the heatmap is drawn, **Then** a cell of similarity 0 has the background colour, a
   cell of similarity 1 is the lightest cell, and lighter means more similar (the order of shades is kept).
3. **Given** the dark or the high-contrast theme, **When** the curves are drawn, **Then** the tension and energy colours each
   have a contrast ratio of at least 3:1 against the background and differ from each other.
4. **Given** the dark theme and an empty song, **When** the plot is drawn, **Then** it is the background colour, not white.

---

### User Story 2 - The light theme is unchanged (Priority: P1)

A musician on the light theme, or on the default system palette, sees exactly the plot they see today.

**Why this priority**: MG-276 is passed; its tests and its pictures must stay valid.

**Independent Test**: Render the plot of the same song with the light theme's palette and with the default palette; every
pixel equals the image drawn with today's fixed colours.

**Acceptance Scenarios**:

1. **Given** the light theme or the default palette, **When** the plot is drawn, **Then** the image is pixel-for-pixel the
   one drawn before this change (white background, today's heatmap and curve colours).
2. **Given** the MG-276 tests, **When** they run, **Then** they pass unchanged.

### Edge Cases

- A palette whose base colour is light but not white (a custom light palette): treated as light; today's fixed colours are
  used, so only the background follows the palette.
- The theme changes while the dock is open: the next paint uses the new palette (the plot reads the palette at paint time).
- The off-screen render used by tests and export uses the plot's own palette, so an exported image matches the screen.
- The table views (Self-similarity, Curves, Tracks, Differences) are not changed here; the Self-similarity table keeps
  today's cell colours.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plot MUST paint its background with the theme's base colour.
- **FR-002**: A theme is dark when its base colour's lightness is below the midpoint (below 128 on a 0-255 scale); the
  studio's dark and high-contrast themes are dark, the light theme and the default palette are light.
- **FR-003**: On a dark theme the heatmap shade MUST move linearly from the base colour at similarity 0 to the fixed light
  ink #96C8FF at similarity 1, with lightness rising with similarity, and the curve frame MUST use the theme's border colour.
- **FR-004**: On a dark theme the tension curve MUST be #FF7878 and the energy curve #6EDC8C; each MUST have a contrast
  ratio of at least 3:1 against the base colour (WCAG 2 contrast for graphical objects).
- **FR-005**: On a light theme the plot MUST draw exactly today's colours (white base gives today's background; today's
  heatmap scale, frame and curve colours), so the rendered image is unchanged.
- **FR-006**: No measurement, metric, model or table changes; only the plot's colours.
- **FR-007**: The plot's values MUST stay readable without colour: the Curves and Self-similarity tables keep listing every
  plotted value, and the two curves keep different hues as well as different lightness on the dark theme.

### Key Entities

- **Plot colours**: background, frame, heatmap scale (from background to ink), tension colour, energy colour; chosen from
  the plot's palette at paint time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the dark and with the high-contrast theme, 0 white pixels appear in the plot's background and the
  background equals the theme's base colour.
- **SC-002**: With the dark and with the high-contrast theme, both curve colours reach a contrast ratio of at least 3:1
  against the background.
- **SC-003**: With the light theme and the default palette, 100% of pixels equal the image drawn with today's colours.
- **SC-004**: The MG-276 evaluation tests pass with no edit.

## Assumptions

- The studio applies its theme as the application palette (MG-1386 token palette), so the plot's palette is the theme's.
- The 3:1 threshold is WCAG 2.1 success criterion 1.4.11 (non-text contrast) for graphical objects.
- The ledger's screenshot is the motivating evidence only; no screenshot is regenerated by this feature.
- Offline, no provider, no spend; no metric the CHART reads is touched.
