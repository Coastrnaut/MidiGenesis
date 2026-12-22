# Feature Specification: MG-2584 Extends MG-596 Main window layout redesign

**Feature Branch**: `feat/spec-ahead-6` (spec folder `2584-mg-2584-extends-mg-596-main-window-layout-redesign`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..tasks and analyze only)

**Input**: User description: "MG-2584 Extends MG-596 Main window layout redesign. Rule-8 addition. Source R8-311 (RR07-0009, RR07-0010, NA-0461, NA-0520, NA-0826, NA-0833). Residual after MG-596: AC1 Ctrl+3 at Simple level shows the instrument browser; AC2/AC3 only the page in front sets the window minimum; AC4 Edit page toolbar labels never overlap; AC5 narrow Tracks dock headers stay readable. Also: saved and reset layouts per page and level are asserted (the Panels tab itself is MG-597); every Compare-candidates tab is named and resolves."

**Dependency**: MG-596 (Studio task pages, pass). Reads MG-395 workspace layouts, MG-602 levels, MG-597 Panels tab, MG-584 IA catalogue, MG-534 clip scan. No unpassed predecessor.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended reversible default, not an owner approval.

- Q: How should the Edit toolbar avoid overlap when the window is narrow? → A: Buttons keep their natural width; those that no longer fit move into a "More" overflow menu at the end of the bar (reachable by Tab and Enter, spoken name "More actions"); text is never squeezed.
- Q: Which window widths and text scales does the overlap check cover? → A: The window's minimum width, 1280 px and 1920 px, each at the default and the largest MG-535 text scale.
- Q: What does "narrow Tracks panel" mean in the check? → A: The Tracks dock resized to 200 px wide; each header either shows its whole name or is elided with "…" and carries its full name in tooltip and accessible text.
- Q: Which saved layouts does the restart check use? → A: Edit at Simple and Arrange at Professional, each changed by hiding one default panel, saved through the window's own close, then restored in a new window on the same settings file.
- Q: Does showing the instrument browser at Simple Arrange change the layout version? → A: No. Only the default table changes; saved layouts keep the current layout version and load unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - At Simple level, Arrange lets me choose an instrument (Priority: P1)

A new musician works at the Simple level. They press Ctrl+3 to go to Arrange, because that is where they choose instruments. The instrument browser is shown there next to the tracks and the instrument preview, so they can pick an instrument for the active track without switching to the Professional level or hunting through menus.

**Why this priority**: AC-1 (backlog.r8_311.ac01). Choosing an instrument is a first-session task; the instrument browser is already a Simple-level item but the Simple Arrange layout does not show it.

**Independent Test**: Offscreen studio window at Simple level, no saved layout. Ctrl+3: the Arrange page is current and the instrument browser panel is visible. Planted fault: Simple Arrange layout without the browser (MG-596 state) fails the test.

**Acceptance Scenarios**:

1. **Given** Simple level and no saved layout, **When** the person presses Ctrl+3, **Then** Arrange shows Tracks, Instrument preview and Instrument browser.
2. **Given** a layout the person saved for Arrange at Simple before this feature, **When** they press Ctrl+3, **Then** their saved layout is shown unchanged (the new default never overrides a saved layout).
3. **Given** Professional level, **Then** Arrange's layout is unchanged.

---

### User Story 2 - The window is only as large as the page in front needs (Priority: P1)

A musician on a 1280x720 screen (or the smaller Mac window) opens the studio. The window's minimum size follows the page they are on, not the largest of all pages, so hidden pages never force the window bigger than the screen.

**Why this priority**: AC-2/AC-3 (backlog.r8_311.ac02, ac03). The macOS run found the Create page's minimum counted while another page was shown.

**Independent Test**: Offscreen window; for each page, the page stack's minimum height equals that page's own minimum (within 1 px); switching pages changes it accordingly. Planted fault: all pages keep their normal size policy, and the minimum stays at the largest page.

**Acceptance Scenarios**:

1. **Given** the Edit page in front, **Then** the stack's minimum is the Edit page's minimum, not the Create page's.
2. **Given** a switch back to Create, **Then** the stack's minimum becomes the Create page's minimum and the page is shown at full size.
3. **Given** a 1280x720 window, **Then** every page fits without clipping (the existing clip scan stays green).

---

### User Story 3 - Labels never overlap and headers stay readable (Priority: P2)

On the Edit page, the toolbar buttons never draw over each other at any window width down to the minimum: buttons that no longer fit move into a "More" overflow menu at the end of the bar. In a narrow Tracks panel, a column header that cannot fit is shortened with an ellipsis ("Mu…" is not acceptable as a bare cut; the full name stays in the tooltip and the spoken name), or the column keeps a minimum width that fits its header.

**Why this priority**: AC-4/AC-5 (backlog.r8_311.ac04, ac05), from the 2026-12-01 screenshots.

**Independent Test**: Offscreen window at the minimum width and at 1280: no two visible Edit-toolbar buttons intersect, and no button's text is cut without an ellipsis and a full tooltip. Tracks panel at 200 px wide: every header either fits or is elided with "…" and keeps its full name in its tooltip and accessible text. Planted faults: two buttons forced to overlap; a header cut without ellipsis.

**Acceptance Scenarios**:

1. **Given** the Edit page at minimum width, **Then** toolbar buttons are pairwise disjoint and readable.
2. **Given** a narrow Tracks panel, **Then** "Mute", "Solo" and "Lock" are either whole or elided with an ellipsis, with the full name in tooltip and spoken name.

---

### User Story 4 - Saved layouts and every candidate view are checked by name (Priority: P2)

Layouts saved per page and level come back after a restart, and "Reset layout" returns the page to its default panels. Every view of Compare candidates (Candidates, Differences, Side by side, A/B, Metrics, Notes, Preferences, Ranking, Revision) is named in the check and opens from its catalogued place, so a missing view cannot hide behind a generic "every catalogued panel resolves" rule.

**Why this priority**: residuals R-IDEA-6221 and R-IDEA-6231.

**Independent Test**: Save a changed layout for Edit at Simple and for Arrange at Professional, restart the offscreen window from the same settings: both come back; Reset restores defaults. A named list of the nine Compare tabs each resolves to a visible tab with its catalogue name. Planted faults: one tab id removed from the named list's target; saved layout key ignored on restart.

**Acceptance Scenarios**:

1. **Given** a saved layout for a page and level, **When** the window restarts, **Then** that page and level show the saved panels; other pages and levels show their defaults.
2. **Given** Reset layout on a page, **Then** its default panels for the current level return and the saved layout for that page and level is cleared.
3. **Given** each of the nine Compare tab ids, **Then** opening it from its catalogued place shows that tab with its catalogue name.

### Edge Cases

- A layout saved under an older layout version is discarded as today (version rule unchanged); no layout version change is made by this feature, so layouts saved before it are kept.
- A page that is hidden must keep its widgets alive (only its size request is ignored), so its state (scroll, selection) is the same when it returns.
- An elided header keeps its full text for screen readers and tooltips; the user never loses a column name.
- Text scale (MG-535) at its largest setting must still satisfy US3.
- Songs and projects are not affected; layouts are per-user view preferences only.
- The Edit page's top row holds the editor tabs and the roll's resize controls. When the tabs do not fit, the tab bar scrolls with its arrow buttons (each tab keeps its whole name, reachable by keyboard as today); only the resize controls move into the "More" menu.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At the Simple level, the default Arrange layout MUST include the instrument browser alongside Tracks and Instrument preview; a saved layout for that page and level MUST take precedence.
- **FR-002**: The window's minimum size MUST be set only by the page in front: non-current pages MUST not contribute their size request, and they MUST keep their state while hidden.
- **FR-003**: The Edit page toolbar (its top row: editor tabs and the roll's resize controls) buttons MUST NOT overlap at the window minimum width, 1280 px and 1920 px, at the default and largest text scale; buttons that do not fit MUST move into a "More" overflow menu (spoken name "More actions", reachable by Tab and Enter) and keep their names and keyboard paths there.
- **FR-004**: Tracks panel column headers MUST, at a dock width of 200 px, either fit or be elided with an ellipsis, keeping the full name in tooltip and spoken name.
- **FR-005**: Layouts saved per page and level MUST be restored after a restart, and Reset layout MUST restore the page's default for the current level and clear that saved layout.
- **FR-006**: The layout check MUST name each of the nine Compare-candidates views (browser, diff, side_by_side, ab, metrics, notes, preferences, ranking, revision) and require each to resolve to its catalogued tab.
- **FR-007**: The layout version MUST NOT change; layouts saved before this feature MUST load unchanged.
- **FR-008**: Every new or changed control MUST keep its keyboard path and spoken name; no state is shown by colour alone; no menu or shortcut is added or changed (keyboard.md unchanged, menu-letter check green).
- **FR-009**: Tests run offscreen, offline, with temporary settings files; no provider is contacted.

### Key Entities

- **PageLayout**: workspace page, level, visible panels; saved under the existing per-user setting key.
- **NamedViewList**: the nine Compare-candidates tab ids with their catalogue names.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At Simple level with no saved layout, Ctrl+3 shows the instrument browser in 100% of runs.
- **SC-002**: For each of the four task pages (Create, Edit, Arrange, Review), the page stack minimum equals that page's own minimum within 1 px.
- **SC-003**: 0 overlapping Edit-toolbar button pairs at the minimum width, 1280 px and 1920 px, at default and largest text scale.
- **SC-004**: 100% of Tracks headers fit or are elided with an ellipsis, with full tooltip text.
- **SC-005**: 2 of 2 saved layouts restored after restart; Reset restores the default in 100% of cases.
- **SC-006**: 9 of 9 named Compare views resolve; each planted fault makes its test fail.

## Assumptions

- "The browser" in AC1 is the instrument browser (the drafted ask: "set instrument @ instrument-browser-screen").
- The Panels tab itself is MG-597 and is not changed here.
- The test ids `backlog.r8_311.ac01..ac05` are the ledger's acceptance tests; AC-2 and AC-3 residuals are covered by extra slots in the same test program.
- No metric registry rows and no song data are involved.

## Notes

- Estimate about 3.5 h. Proposed split if needed: MG-2584a layout rules (US1, US2, US4: Qt-free default table plus window checks) and MG-2584b label and header fitting (US3).
