# Feature Specification: MG-2560 Extends MG-540 Manual accessibility review

**Feature Branch**: `feat/spec-ahead-6` (spec folder `2560-mg-2560-extends-mg-540-manual-accessibility-review`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..tasks and analyze only)

**Input**: User description: "MG-2560 Extends MG-540 Manual accessibility review. Rule-8 addition. Source R8-287 (RR04-0019, NA-0594). AC-1: text meets the contrast target in every theme on the Edit screen (backlog.r8_287.ac01). AC-2: Narrator, high-contrast and Axe.Windows checks over the surfaces added since MG-540 (backlog.r8_287.ac02). Owner-only walkthrough results stay pending; no compliance claims; no downloads."

**Dependency**: MG-540 (pass): the owner's Narrator and high-contrast review document, its expected-announcement table and its structure checker. Reads MG-533 theme palette and contrast audit. No unpassed predecessor.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every piece of text on the Edit screen is readable in every theme (Priority: P1)

A musician with low vision works on the Edit screen in the light, dark or high-contrast theme. Every visible text on that screen (tab labels, roll labels, track names in the Tracks panel, status text, buttons, headers) has enough contrast against what is behind it. Today the audit checks the theme's colour pairs in the abstract; this feature checks the text the Edit screen actually shows.

**Why this priority**: AC-1 (backlog.r8_287.ac01). A palette can pass while a widget overrides a colour and fails.

**Independent Test**: Open the studio offscreen on the Edit screen with a small song in each of the three themes; walk every visible widget that draws text and compare its text colour with its background colour: each pair reaches 4.5:1 (normal text) or 3:1 (large text at least 18 pt, or 14 pt bold), disabled text is listed as exempt. A planted widget with grey text on grey fails the check and names the widget. With the MG-540 state (palette-only audit), the planted widget passes and the test fails.

**Acceptance Scenarios**:

1. **Given** the Edit screen in each theme, **When** the check walks the visible text widgets, **Then** every non-exempt pair meets its target and the report names theme, widget object name, colours and ratio.
2. **Given** a widget whose style sheet overrides the palette, **Then** the check uses the colours the widget actually draws with.
3. **Given** a failing pair, **Then** the check fails and names the widget; the report never says "compliant".

---

### User Story 2 - The owner's review covers the surfaces added since MG-540 (Priority: P1)

The owner walks through the studio with Narrator, a Windows contrast theme and the Axe.Windows scanner. The review document gives them a script for every surface added since MG-540 (for example the Review hub sections, the approval inbox, the candidate decisions window, the Panels tab, the Settings window, the start screen, the guided tour), with the keys to press and the expected announcement of each control. Results stay "pending" until the owner records them.

**Why this priority**: AC-2 (backlog.r8_287.ac02).

**Independent Test**: The review document's surface list matches the studio's current list of top-level surfaces (docks, Review sections, dialogs from the IA catalogue) with every surface added since MG-540 covered by a Narrator script, a high-contrast script and an Axe.Windows script. The expected-announcement table has rows for each control those scripts reach, and the automated comparison with the live studio passes. A planted new surface without scripts fails the check. Every result is "pending".

**Acceptance Scenarios**:

1. **Given** the IA catalogue's surfaces, **When** the structure check runs, **Then** every surface added since MG-540 has the three scripts, or a listed reason why it is out of scope.
2. **Given** the expected-announcement rows, **When** compared with the live studio offscreen, **Then** object name, role and spoken name match for every row.
3. **Given** an Axe.Windows script, **Then** it tells the owner how to run the scanner they installed themselves; the build, tests and gates never download or run it.
4. **Given** any script, **Then** its status is pending unless a record file from the owner exists; no automated run marks it performed.

### Edge Cases

- Text drawn on custom canvases (the piano roll) is checked through the canvas's token colours, as the MG-533 audit does, and labelled as such.
- Large text (at least 18 pt, or 14 pt bold) uses the 3:1 target; the size is read from the widget's font.
- Hidden widgets and widgets off-screen in a scroll area are skipped and counted separately.
- A Windows contrast theme cannot be switched on by a test; its script stays owner-only and the automated check covers the studio's own high-contrast theme.
- The review document never claims conformance ("WCAG compliant", "fully accessible", "Narrator verified" stay forbidden).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An automated check MUST walk every visible text-drawing widget of the Edit screen in the light, dark and high-contrast themes and compute the contrast of its drawn text colour against its drawn background colour.
- **FR-002**: Each pair MUST reach 4.5:1 for normal text and 3:1 for large text (at least 18 pt, or 14 pt bold); disabled text is exempt and listed.
- **FR-003**: The check MUST name theme, widget, colours and ratio for every failing pair and fail on any failure; the report states design targets only.
- **FR-004**: The review document MUST list every surface added since MG-540, each with a Narrator script, a high-contrast script and an Axe.Windows script (preconditions, numbered steps with keys, expected results), or a reason it is out of scope.
- **FR-005**: The expected-announcement table MUST gain rows for every control the new scripts reach, and the existing automated comparison with the live studio MUST cover them.
- **FR-006**: The structure checker MUST refuse a surface from the catalogue that is newer than MG-540 and has neither scripts nor a stated reason.
- **FR-007**: Results MUST stay pending without an owner record; no compliance wording; automated evidence labelled automated.
- **FR-008**: Nothing downloads, installs or runs Axe.Windows or Narrator in the build, tests or gates; the scripts are for the owner's own tools.
- **FR-009**: Tests run offscreen and offline; no song file or user setting outside a temporary folder is written.

### Key Entities

- **ContrastRow** (extended): theme, widget object name, foreground, background, font size class (normal | large), ratio, target, pass, exempt reason.
- **SurfaceEntry**: catalogue id, added in (MG id), scripts present (Narrator, high contrast, Axe.Windows) or out-of-scope reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of visible non-exempt text pairs on the Edit screen meet their target in all three themes.
- **SC-002**: 100% of surfaces added since MG-540 have the three scripts or a stated reason.
- **SC-003**: 100% of new expected-announcement rows match the live studio.
- **SC-004**: 0 results marked performed without an owner record; 0 compliance claims.
- **SC-005**: Each planted fault (grey-on-grey widget; new surface without scripts) makes its test fail.

## Assumptions

- "Since MG-540" means catalogue surfaces whose owning feature id is later than MG-540 in the IA catalogue, or surfaces absent from the MG-540 review document's surface list.
- The owner installs Axe.Windows and runs Narrator; the walkthrough itself is owner-only real validation, as in MG-540.
- No metric registry rows; this is an accessibility check, not a musical metric.

## Notes

- Estimate about 3 h (one Qt check, document additions, checker rule). Proposed split if exceeded: MG-2560a Edit-screen contrast walk (US1) and MG-2560b review-document coverage (US2).
