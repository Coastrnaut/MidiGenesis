# Feature Specification: MG-2787 Extends MG-541 Accessibility gate

**Feature Branch**: `feat/r7-g110-studio-window` (spec folder `2787-mg-2787-extends-mg-541-accessibility-gate`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2787 (rule-8 addition to the passed MG-541; source R8-514, units NA-0601, NA-0603, NA-0610).
AC-1: measure text contrast on custom-drawn canvases (backlog.r8_514.ac01). AC-2: extend the reading-order rule from
dialogs to panels (backlog.r8_514.ac02). AC-3: fix Axe.Windows rule errors from the Qt UIA bridge (backlog.r8_514.ac03).
AC-4 (full-review residual of codex-wave-010:64, partial): original text and focus recover with a predictable Tab exit
independent of the error dialog's text; the invalid-prompt recovery case within the MG-541 gate. Each test has a
planted variant: the MG-541 passed state must be caught.

**Dependency**: extends the passed MG-541 gate (keyboard traps, Space, names, colour-only status, token contrast of
standard widgets) and the MG-608 Round 4 rules it shares (reading order on dialogs only).

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Which prompt and refusal does AC-4 mean? → A: the Compose page's description field and its refusal line (empty
  description, no song, unavailable AI backend). The refusal is shown on the page, not in a modal dialog; "independent
  of the error-dialog text" means the recovery outcome must not depend on the refusal's wording.
- Q: Where is a text's colour "under it" taken? → A: at the text box's anchor point plus one pixel inward (the first
  painted pixel of the glyph box), from the last opaque or composited rectangle covering that point in paint order.
- Q: Which panels does AC-2 cover? → A: every QDockWidget of the Studio 2.0 shell window, each raised in turn, after
  each workspace page is shown; panels in a closed state are opened first.
- Q: Are the Axe.Windows rule names reproduced? → A: the rules carry our own ids (uia.bounds_empty,
  uia.bounds_outside_parent, uia.name_whitespace, uia.name_length), each noting the Axe.Windows
  rule it mirrors; no tool output is claimed.

- Q: Is "help text equal to the name" one of the checked rules? → A: no. It was in the first draft, but it could not be
  confirmed as an Axe.Windows error rule from the sources at hand, and the studio's status-bar texts mirror their
  text in the help text by a passed contract (MG-590, test_connection_status_indicator). It is left out rather than
  claimed; the four rules kept are the bounds and name rules.
- Q: Which parents count as clipping for "bounds outside the parent"? → A: scroll areas and their viewports, and tab bars
  (they scroll their tabs, and Qt does not mark a scrolled-out tab offscreen); a floating dock is a window of its own and
  is not compared with the main window.
- Q: Which elements are on screen for the bounds rules? → A: elements Qt reports visible and not offscreen, whose
  widget (when there is one) has a visible part on screen; a shown widget with nothing on screen counts as offscreen,
  as Axe.Windows skips offscreen elements. The scan prints how many it skipped.
- Q: Does F6 land on the panel help button now that it comes first in Tab order? → A: no; F6 lands on the panel's own
  first control (MG-528 journeys unchanged) and the help button is one Shift+Tab away.
- Q: What about elements Qt's bridge adds itself (no product widget behind them)? → A: two kinds are Qt-owned and
  cannot be changed without Qt's private API: a table view's corner button (a Pane with no object, 0x0 while the
  vertical header is hidden) and the main window's dock-area tab bars. They are counted and printed by the scan, not
  checked, and listed here as Qt bridge exceptions for the owner's Axe.Windows run (AX-R4). Every product element is
  checked and every product finding is fixed (found in the first scans: over-long names on the cost label, the playing report and the musical
  tool descriptions; 4 panels whose help button came after their content in Tab order; the refused description lost the focus).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Text drawn on the piano roll canvas is readable in every theme (Priority: P1)

A person with low vision reads note labels and badges on the piano roll. The passed gate measured only standard widget
colours, so text painted on the canvas itself was never measured. Every text the canvas draws is measured against the
colour actually under it, in the light, dark and high-contrast themes, and must reach 4.5:1.

**Independent Test**: backlog.r8_514.ac01 and backlog.r8_514.ac01_planted.

**Acceptance Scenarios**:

1. **Given** a piano roll scene with labelled notes on several tracks (active and context layers, a selected note),
   **When** its canvas is measured in each of the three themes, **Then** every drawn text has a measured row and every
   row is at least 4.5:1.
2. **Given** a canvas with one planted low-contrast text, **When** measured, **Then** that text is reported with its
   ratio and position.
3. **Given** the passed state (no canvas measurement), **When** the same oracle reads it, **Then** the planted test
   reports the low-contrast text as missed.

### User Story 2 - Panels read in a predictable order (Priority: P1)

A keyboard and screen-reader user moves through a docked panel with Tab. The reading-order rule (the Tab cycle may move
back up the screen only once, at the wrap) applied to dialogs only; it now applies to every panel of the Studio 2.0
shell too.

**Independent Test**: backlog.r8_514.ac02 and backlog.r8_514.ac02_planted.

**Acceptance Scenarios**:

1. **Given** every docked panel of the Studio 2.0 shell, **When** its Tab cycle is walked, **Then** no panel moves up
   more than once, and the number of panels scanned is reported.
2. **Given** a planted panel whose Tab order jumps up and down, **When** scanned, **Then** it is reported; the passed
   (dialog-only) rule misses it and is caught.

### User Story 3 - The accessibility tree passes the bridge rules Axe.Windows checks (Priority: P2)

A screen-reader user relies on what Qt's bridge to UI Automation exposes. Elements with empty bounds, bounds outside
their parent, a whitespace-only name or a name over 512 characters are errors in
Axe.Windows. The studio window's accessibility tree is checked for each and every error found is fixed.

**Independent Test**: backlog.r8_514.ac03 and backlog.r8_514.ac03_planted.

**Acceptance Scenarios**:

1. **Given** the Studio 2.0 window with each workspace page shown, **When** its accessibility tree is checked, **Then**
   there are 0 errors and the number of elements checked is reported.
2. **Given** a planted tree with one element per rule, **When** checked, **Then** each rule reports its element; the
   passed state (no bridge rules) is caught.

### User Story 4 - An invalid prompt never loses the text or the focus (Priority: P2)

A person submits a description on the Compose page that is refused (for example no song can be made from it, or no AI backend is available). After the refusal, the prompt field holds the same text,
has the keyboard focus, and Tab leaves it to the same next control as before, whatever the refusal message says.

**Independent Test**: backlog.r8_514.ac04 and backlog.r8_514.ac04_planted.

**Acceptance Scenarios**:

1. **Given** a refused prompt, **When** the refusal is shown and dismissed, **Then** the text is unchanged, focus is in
   the prompt field and Tab moves to the control that followed it before.
2. **Given** two refusal messages of different text, **When** each is shown, **Then** the outcome of scenario 1 is the
   same.
3. **Given** a planted recovery that clears the text or drops the focus, **When** checked, **Then** it is caught.

### Edge Cases

- Text drawn over a translucent ghost note is measured against the composited colour.
- Text over no rectangle is measured against the canvas background.
- A panel with fewer than two Tab-focusable controls has no order to check (counted as scanned, no finding).
- An element clipped by a scrolling viewport parent may lie partly outside it; that is not uia.bounds_outside_parent.
- Hidden or zero-size elements in the accessibility tree that are off screen because their page is not shown are not
  errors (each page is shown before its scan).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every text drawn on the piano roll canvas MUST be measured against the topmost colour under its anchor,
  composited through translucent layers, in the light, dark and high-contrast themes; below 4.5:1 is a finding with its
  text, position, theme and ratio.
- **FR-002**: The reading-order rule MUST apply to every docked panel of the Studio 2.0 shell: more than one upward
  move (over 24 px) in a panel's Tab cycle is a finding naming the panel and the chain.
- **FR-003**: The studio window's accessibility tree MUST be checked for: empty or zero-size bounds of a visible
  element, bounds not inside the parent's bounds, a whitespace-only name, a name over 512 characters. Each is a finding with the element path and rule.
- **FR-004**: Every finding of FR-001..003 in the product MUST be fixed; the scans report 0 findings.
- **FR-005**: After a refused prompt, the prompt text MUST be unchanged, the prompt field MUST have the focus, and Tab
  MUST move to the control that followed it before the refusal, independent of the refusal's text.
- **FR-006**: Each test MUST have a planted variant in which the MG-541 passed state (widget contrast only, dialog-only
  order, no bridge rules, no recovery rule) fails the same oracle.
- **FR-007**: No provider is contacted, nothing is downloaded; the scans run on the offscreen platform.

### Key Entities

- **Canvas text row**: text, position, theme, ink colour, colour under it, ratio.
- **Accessibility element snapshot**: path, role, name, help text, visible, bounds, parent.
- **Finding**: rule id, surface or element, detail.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of drawn canvas texts are measured in all three themes, 0 below 4.5:1.
- **SC-002**: Every docked panel is scanned; 0 reading-order findings.
- **SC-003**: 0 bridge-rule errors on the studio window; 4 of 4 planted rule cases reported.
- **SC-004**: The refused-prompt recovery holds for 2 of 2 refusal texts.
- **SC-005**: 4 of 4 planted variants catch the passed state.

## Assumptions

- The piano roll is the studio's custom-drawn canvas with text; other painted widgets are listed as follow-up when not
  measured here.
- The bridge rules here are a subset of Axe.Windows' error rules as they apply to the Qt bridge; a real Axe.Windows or
  Accessibility Insights run stays with the owner (AX-R4); nothing is downloaded or installed.
- Goldens are unchanged unless a product fix requires it (named then).
