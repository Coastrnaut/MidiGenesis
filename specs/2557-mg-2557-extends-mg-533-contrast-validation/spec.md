# Feature Specification: MG-2557 Extends MG-533 Contrast validation

**Feature Branch**: `feat/r7-g114-studio-window` (group R7-G114; no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2557 Extends MG-533 Contrast validation. Rule-8 addition to the passed MG-533. Source R8-284. AC-1: meet painted colour contrast page @ studio-screen. AC-2: measure selection focus contrast @ capture-report. AC-3: meet tab bar label contrast per theme @ studio-screen (lead GUI-1: the MG-533 contrast audit has no tab bar case). AC-4: AI composer dock tab bar illegible (faint tabs, none selected); make tab labels legible at contrast targets. AC-5: AI composer dock: unselected tabs faint and hard to read. Each with a planted variant: MG-533 behaviour reverted to its passed state, so this ask fails."

**Dependency and context**: Extends MG-533 (pass). MG-533 audits the colour roles the studio window holds after a theme
is applied (a palette table, `tools/repo_check/data/ux/contrast-audit.md`) and the drawn text of nine standard controls in
one test dialog. It never looks at what a real studio page paints, at the focus and selection indicators as drawn, or at
tab bars. MG-2787 added a contrast measure for text painted on the piano-roll canvas. The two native captures named in
AC-4 and AC-5 (Windows 11 style, dark system scheme, 2026-12-01) show the AI composer dock's tab labels faint, with no
tab looking selected. Colours are per-user presentation; the song and stored projects are never touched.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: What is "a page" for AC-1? → A: Each workspace page of the Studio 2.0 window (the pages its page switcher shows), with the docks of that page, in each of the three themes (light, dark, high contrast).
- Q: Which painted text is measured? → A: Every shown, enabled widget on the page that draws a text of its own (labels, buttons, tool buttons, check and radio boxes, line edits, combo boxes, group box titles), measured as drawn: the widget is rendered and its label colour is compared with the face it sits on. Disabled widgets are exempt (MG-533's documented exception). Widgets drawing no glyph (empty text) are skipped and counted.
- Q: How are focus and selection measured (AC-2)? → A: Focus: a control is rendered without and with keyboard focus; the pixels that change are the indicator, and the indicator's contrast against the unfocused colour at the same pixel must reach 3:1. Selection: a list with one selected row is rendered; the selected row's face against the unselected row's face, or its indicator pixels against the unselected face, must reach 3:1. Each measured row is written to a capture report (a text file in the test's work folder, also printed).
- Q: What does "selected" mean for a tab bar (AC-4)? → A: The current tab must be told apart from the others by more than colour of the same lightness: some pixel inside the current tab that is not text must differ from the unselected tabs' face by at least 3:1 (an indicator such as an underline or a distinct face). A tab bar where every tab looks the same fails.
- Q: Which style is used? → A: The style the studio uses for the theme (MG-533's `styleForTheme`: Windows 11 when the scheme agrees with the theme, else Fusion; on a platform without Windows 11, the platform default), under both simulated system colour schemes, as in MG-533's rendered-controls test.
- Q: The Approvals tab of the AC-4 capture is no longer in the AI composer dock (MG-596 moved it to the Review hub). What does AC-4 check? → A: The AI composer dock at the Professional level with a song workspace, a professional-level tab (Run controls) current, and the Review hub's Approvals views with the Approvals inbox current. Reversible default.
- Q: What is the planted variant? → A: For each AC, a planted fault of exactly that kind (faint painted text, an invisible focus change, a tab bar with faint labels or no selected tab) is reported by the new check, while MG-533's passed palette audit of the same window reports nothing. That shows the ask fails when only the passed MG-533 behaviour is in place.
- Q: Where is the capture report written and named? → A: `contrast-capture-report.txt` in the test's temporary work folder (deleted with it), its full text also printed to the test log; nothing is written into the repository. Reversible default.
- Q: How long may each check run? → A: Each registered test finishes within its 600 s timeout on the offscreen platform; a page or tab bar that cannot be shown within 5 s is a failure with its name, not a hang. Reversible default.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Readable text on every studio page (Priority: P1)

A musician with low vision opens each page of the studio in the theme they picked and can read every label and
button text the page draws, not only the colours the theme defines.

**Why this priority**: A colour table that passes does not prove the drawn page passes; styles and local colour
overrides can still paint faint text.

**Independent Test**: backlog.r8_284.ac01 renders every page in every theme and measures each text widget as drawn.

**Acceptance Scenarios**:

1. **Given** any theme and any workspace page, **When** the page is shown, **Then** every shown, enabled text widget's drawn text reaches 4.5:1 against its drawn face.
2. **Given** a planted label with faint text on a page, **When** the check runs, **Then** it is reported with its ratio, and the MG-533 palette audit of the same window passes (backlog.r8_284.ac01_planted).

---

### User Story 2 - Visible focus and selection, measured in a report (Priority: P1)

A keyboard user can see where focus is and which row is selected in every theme; the measurements are written to a
report a reviewer can read.

**Independent Test**: backlog.r8_284.ac02 renders focus and selection states and writes the capture report.

**Acceptance Scenarios**:

1. **Given** any theme, **When** a button, a line edit, a list and a tab bar take keyboard focus, **Then** the focus indicator reaches 3:1 against the unfocused colour.
2. **Given** any theme, **When** a list row is selected, **Then** the selected row is told apart from an unselected row by at least 3:1.
3. **Given** a run, **When** it ends, **Then** the capture report lists each measured row (theme, control, state, ratio, target, pass) and the totals.
4. **Given** a planted control whose focus changes nothing visible, **When** the check runs, **Then** it is reported, and the MG-533 palette audit passes (backlog.r8_284.ac02_planted).

---

### User Story 3 - Legible tab bars, with a visible current tab (Priority: P1)

Every tab bar of the studio window, the AI composer dock's in particular, shows every tab label legibly in every
theme, and the current tab is visibly marked.

**Independent Test**: backlog.r8_284.ac03 (every tab bar, every theme), backlog.r8_284.ac04 (AI composer dock: legible
labels and a marked current tab; the Review hub's Approvals views), backlog.r8_284.ac05 (AI composer dock: unselected tabs,
the Brief tab current).

**Acceptance Scenarios**:

1. **Given** any theme and system scheme, **When** the studio window is shown, **Then** each tab label of each shown tab bar reaches 4.5:1 against its tab's face.
2. **Given** the AI composer dock at the Professional level with a song workspace (every composer tab shown) and a professional tab current, and the Review hub's Approvals views (where the Approvals tab of the capture lives since MG-596), **When** they are drawn, **Then** every label is legible and the current tab carries an indicator of at least 3:1 against the unselected tab face.
3. **Given** the AI composer dock with the Brief tab current, **When** it is drawn, **Then** every unselected tab label reaches 4.5:1.
4. **Given** a planted tab bar with faint labels, or with no marked current tab, **When** the checks run, **Then** each is reported, and the MG-533 palette audit passes (backlog.r8_284.ac03_planted, ac04_planted, ac05_planted).

### Edge Cases

- A tab scrolled out of view (tab bar scroll buttons) is measured after it is made current, or counted as skipped with its name.
- A tab partly under the bar's scroll buttons is measured only beside them; when too little of it shows to hold a label
  it is counted as skipped with its name (review 2026-12-22, batch P: Fusion's scroll arrows, 4.35:1, and a disabled native
  arrow, 1.64:1, were read as the labels of the tabs under them). The AI composer checks run with the native style and
  with Fusion, which the studio uses where the native style ignores the theme and which macOS's offscreen runs draw with.
- Elided tab text is still measured on its drawn glyphs.
- A widget smaller than the measuring inset (under 10 px in either direction) is skipped and counted.
- A widget with a local style sheet is measured as drawn, like any other.
- The offscreen platform draws no native Windows 11 visuals when that style is missing; the run names the style it used.
- Disabled text stays exempt (MG-533 exception); the count of exempt widgets is printed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST be checked page by page: every workspace page in each of the three themes, each shown, enabled text widget measured as drawn, target 4.5:1 unrounded.
- **FR-002**: Focus indicators of a push button, a line edit, a list and a tab bar MUST be measured as drawn in each theme against the unfocused colour at the same pixels, target 3:1.
- **FR-003**: Selection of a list row MUST be measured as drawn in each theme, target 3:1 between the selected and the unselected row.
- **FR-004**: The focus and selection measurements MUST be written to a capture report (plain text `contrast-capture-report.txt`, one row per measurement, with totals) in the test's temporary work folder and printed; nothing is written into the repository.
- **FR-005**: Each label of each shown tab bar of the studio window MUST reach 4.5:1 against its tab's drawn face, in each theme, under both simulated system colour schemes.
- **FR-006**: The current tab of the AI composer dock MUST carry a non-text indicator of at least 3:1 against the unselected tab face, in each theme: either its face differs from the unselected face by 3:1, or one pixel row inside it spans at least 60 % of the tab's width with pixels at 3:1 against the unselected face (an underline or edge line).
- **FR-007**: Where a check finds a fault in the product, the product MUST be fixed so the check passes; the fix changes presentation only (no song, stored project or setting format change).
- **FR-008**: Each AC MUST have a planted variant in which a fault of its kind is caught by the new check while MG-533's palette audit of the same window passes.
- **FR-009**: No document or test MUST claim WCAG conformance; the targets are design targets, as in MG-533.
- **FR-011**: Each registered check MUST finish within 600 s; a page or tab bar not shown within 5 s fails with its name.
- **FR-010**: The checks MUST start no process and make no network connection; Qt runs on the offscreen platform with a timeout.

### Key Entities

- **Painted text row**: page, theme, widget name and class, text, drawn text colour, drawn face, ratio, target, pass.
- **Indicator row**: theme, control, state (focus or selection), ratio, target, pass.
- **Tab row**: theme, scheme, tab bar name, tab label, current or not, label ratio, indicator ratio (current tab only).
- **Capture report**: the indicator rows and totals, written per run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 painted text rows below 4.5:1 over all pages and three themes; the number of measured rows is printed and above zero for every page.
- **SC-002**: 0 focus or selection rows below 3:1 over three themes; the capture report exists and lists every row.
- **SC-003**: 0 tab labels below 4.5:1 over every tab bar, three themes and two system schemes.
- **SC-004**: The AI composer dock's current tab indicator is at least 3:1 in all three themes, with the Approvals tab and with the Brief tab current.
- **SC-005**: Each of the five planted variants is caught by the new check and missed by MG-533's palette audit.

## Assumptions

- The theme, style rule and palette come from MG-533 unchanged; this feature adds measurements and presentation fixes only.
- The offscreen platform with the Windows 11 style when present stands in for the native capture; real screen-reader or native screen captures are out of scope.
- MG-2787's canvas text measure already covers text painted on the piano roll canvas and is not repeated here.
- The contrast audit document of MG-533 keeps its table; this feature adds no row to it.
