# Feature Specification: Piano roll in the system high-contrast colours

**Feature Branch**: `feat/g-pianoroll`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1558 (CAP-0192, split part 3; actor musician; artifact piano roll). AC-3: In the system high-contrast
theme the piano roll takes its background, text, highlight and cursor colours from the system palette pairs, and the
selected note outline uses the system highlight colour. Test `backlog.cap_0192.ac03_roll_uses_system_contrast_palette`
(AC-4 and AC-5 are merged into AC-3).

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Which studio theme choices take the system pairs while the system high-contrast theme is on? → A: "Follow system theme" and the studio's own "High contrast" choice; an explicit Light or Dark choice keeps the studio colours.
- Q: Which system colour draws the beat lines, which are fainter than bar lines today? → A: The system window-text colour, drawn dashed as today, so they stay told apart from bar lines without a fifth colour.
- Q: What is "the cursor"? → A: The play cursor (playhead line and loop band); the roll has no text caret.
- Q: Do the selection count and banners on the roll change? → A: Yes: they are roll text on the roll background, so they take window text on window.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read the roll in my own high-contrast colours (Priority: P1)

A musician with low vision runs the operating system's high-contrast theme with colours chosen for their eyes. When
they open the piano roll, its canvas, text, selection and play cursor use those same system colours instead of the
studio's own high-contrast colours, so the roll looks like the rest of their system.

**Why this priority**: the roll is the main editing surface; if it ignores the person's chosen contrast colours they
cannot read it reliably.

**Independent Test**: switch the system high-contrast theme on (simulated in the test) with known system colours,
open the roll, select a note, and read the colours the roll draws with.

**Acceptance Scenarios**:

1. **Given** the system high-contrast theme is on with known window, window text, highlight and highlighted-text
   colours, **When** the roll is shown, **Then** its background is the system window colour and its text the system
   window-text colour.
2. **Given** the same, **When** a note is selected, **Then** the selected note's outline is the system highlight
   colour.
3. **Given** the same, **When** the play cursor (playhead) is shown, **Then** it is drawn in the system highlight
   colour.
4. **Given** the system high-contrast theme is off, **When** the roll is shown in any studio theme, **Then** the roll
   draws exactly as before this feature.
5. **Given** the system high-contrast theme is switched on or off while the studio runs, **When** the studio receives
   the theme change, **Then** the roll follows without a restart.

### Edge Cases

- The person picked an explicit studio theme (Light or Dark) while the system high-contrast theme is on: the explicit
  choice wins, as today; only "Follow system theme" and the studio's own "High contrast" choice take the system pairs.
- The studio's own "High contrast" choice while the system high-contrast theme is off: the studio's token colours stay
  (no system pairs exist to take).
- Track colours of notes are not system colours: they keep the studio palette, and notes stay told apart by their
  patterns, outlines and labels (non-colour cues unchanged).
- A system colour pair that is not opaque is used as opaque (the system pairs are opaque colours).
- Platforms without a system high-contrast flag: nothing changes there.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While the system high-contrast theme is on and the studio follows the system theme or uses its own
  high-contrast theme, the roll MUST draw its background (both row shades) with the system window colour.
- **FR-002**: In that state the roll's text (selection count and banners included), bar lines and beat lines MUST use the system window-text colour (beat lines keep their dashed line).
- **FR-003**: In that state the selected note outline, selection marks and lasso MUST use the system highlight
  colour.
- **FR-004**: In that state the play cursor (playhead line and loop band) MUST use the system highlight colour.
- **FR-005**: Outside that state the roll MUST draw exactly as before (same colours for every theme).
- **FR-006**: The roll MUST follow a system theme change while the studio runs.
- **FR-007**: Track colours, patterns, outlines and labels of notes MUST stay as before.
- **FR-008**: The system colours MUST only be read for display: they are never saved with the song or the settings and
  never sent anywhere.

### Key Entities

- **System contrast pairs**: the four system colours window, window text, highlight and highlighted text, read from
  the operating system while its high-contrast theme is on.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With simulated system pairs, 100% of the checked roll colours (background, row shade, text, grid lines,
  selected outline, playhead) equal the corresponding system colour.
- **SC-002**: With the system high-contrast theme off, the roll's colours for Light, Dark and High contrast are
  identical to that theme's design-token colours (the colours the roll used before this feature).

## Assumptions

- The system pairs are those Windows reports for its high-contrast theme (window, window text, highlight, highlighted
  text); other platforms report none and keep today's behaviour.
- The cursor is the play cursor (playhead); the roll draws no separate text caret.
- The test simulates the system theme and its colours; no real system setting is changed.
