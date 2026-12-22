# Feature Specification: MG-2558 Extends MG-534 DPI scaling

**Feature Branch**: `feat/r7-g114-studio-window` (group R7-G114; no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2558 Extends MG-534 DPI scaling. Rule-8 addition to the passed MG-534. Source R8-285. AC-1: render dense arrangement without clipping @ piano-roll-screen. AC-2: show control accessible name @ accessibility-tree at every scale. AC-3: boundary click between adjacent short notes at fractional scale (125%) follows a documented tie rule. AC-1 and AC-2 each with a planted variant: MG-534 behaviour reverted to its passed state, so this ask fails."

**Dependency and context**: Extends MG-534 (pass). MG-534 runs the studio at 100, 125, 150 and 200 % display scale
(toolkit scaling on the offscreen platform). It scans the legacy window's default layout with a three-track song for
clipped controls and clicks note centres on the legacy piano roll. It never shows a dense song on the Studio 2.0 piano
roll screen, never reads the accessible names at a scale other than 100 %, and never clicks on the boundary between two
adjacent notes, where the rounding of a fractional scale decides which note is hit. Songs and stored projects are never
changed.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: What is a "dense arrangement"? → A: 16 tracks with long names (about 40 characters), 64 notes each, including runs of adjacent 1/16 notes, shown on the Studio 2.0 Edit page (the piano roll screen) in a 1280 x 800 logical window.
- Q: What is "without clipping"? → A: MG-534's clip rule (no shown control smaller than it needs, at the normal and a 1.5x application font), applied to every control of the piano roll screen with the dense song, every tabbed panel of that page raised in turn.
- Q: Which names are checked at each scale (AC-2)? → A: MG-529's naming rules over the Studio 2.0 window on every workspace page, plus one rule for scaling: a spoken name must never be the elided form of a caption (ending in the ellipsis character "…") because the caption was cut to fit. The scan runs in each scale run.
- Q: What is the tie rule at a note boundary (AC-3)? → A: Each note covers the half-open span from its start to its end: the pointer's logical position belongs to the note whose span contains it, so the exact boundary point belongs to the later note. On the Studio 2.0 piano roll the position is first floored to whole logical pixels (its integer note rectangles); on the legacy piano roll it is used as it is. At a fractional scale, a click on any device pixel whose logical position lies before the boundary selects the earlier note and any at or after it the later note.
- Q: What is the planted variant? → A: AC-1: a control of the piano roll screen planted below its minimum size is caught by the dense scan, while MG-534's passed scan (legacy window, three-track song) reports nothing. AC-2: a control whose spoken name is an elided caption is caught, while MG-529's passed scan reports nothing. AC-3: a hit rule with an inclusive right edge (the legacy roll's earlier rule) gives the boundary to the earlier note and fails the oracle, while MG-534's centre clicks pass on it.
- Q: How are the scale runs registered? → A: As MG-534: backlog.r8_285.ac01 and ac02 run at 100 % and again as `_125`, `_150` and `_200` with the toolkit scale factor set; ac03 runs at 125 %; each planted variant once at 100 % (ac03_planted at 125 %). Each test has a 600 s timeout. Reversible default.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A dense song fits the piano roll screen at every scale (Priority: P1)

A musician on a 125 % or 150 % laptop display opens a 16-track song on the piano roll screen; no control of the
screen is cut off.

**Independent Test**: backlog.r8_285.ac01 (each scale run), backlog.r8_285.ac01_planted.

**Acceptance Scenarios**:

1. **Given** the dense song on the Edit page at 100/125/150/200 %, **When** the clip scan runs at the normal and a 1.5x font, **Then** 0 clipped controls are reported, more than 20 controls are judged (the Edit page holds 36 at 100 %; MG-534's 483 were the legacy window with every dock) and the roll shows all 16 tracks.
2. **Given** a planted control below its minimum size on the Edit page, **When** the scan runs, **Then** it is reported, and MG-534's passed scan of the legacy default layout reports nothing.

---

### User Story 2 - Every control keeps its spoken name at every scale (Priority: P1)

A screen-reader user at 150 % or 200 % hears the full name of each control, not a name cut to fit the scaled layout.

**Independent Test**: backlog.r8_285.ac02 (each scale run), backlog.r8_285.ac02_planted.

**Acceptance Scenarios**:

1. **Given** the Studio 2.0 window at each scale, **When** every workspace page is shown, **Then** MG-529's naming scan reports 0 defects and no spoken name is an elided caption.
2. **Given** a planted button named by its elided caption, **When** the scan runs, **Then** it is reported, and MG-529's passed scan reports nothing.

---

### User Story 3 - A click on the boundary of two short notes picks a predictable note (Priority: P2)

A musician at 125 % clicks exactly where one 1/16 note ends and the next begins; the later note is selected, and
one device pixel earlier the earlier note is.

**Independent Test**: backlog.r8_285.ac03 (run at 125 %), backlog.r8_285.ac03_planted.

**Acceptance Scenarios**:

1. **Given** two adjacent 1/16 notes on the Studio 2.0 piano roll and on the legacy piano roll at 125 %, **When** clicks are sent at the exact boundary point and at the device pixel centres around it (three before, two after), **Then** each click selects the note the tie rule names.
2. **Given** the inclusive-right-edge rule, **When** the same oracle runs, **Then** it fails at the boundary, while MG-534's centre-click check passes on that rule.

### Edge Cases

- A boundary that falls inside a device pixel: that pixel's logical position decides (the pixel's centre is used).
- A note shorter than one logical pixel: out of scope (the tie rule still applies to its span; no click target is promised).
- A pointer exactly on a note's resize handle: the handle rules of MG-407/MG-421 decide the part; the tie rule decides the note.
- Scale runs where the offscreen platform cannot apply the scale fail at MG-534's scale check first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The piano roll screen MUST show the dense song with 0 clipped controls at 100, 125, 150 and 200 % and at the normal and a 1.5x font.
- **FR-002**: The naming scan MUST report 0 defects on every workspace page of the Studio 2.0 window at each scale, and no spoken name MUST be an elided caption.
- **FR-003**: Both piano rolls MUST follow the half-open tie rule of the Clarifications at 125 %; where a roll does not, it MUST be fixed in its hit rule (presentation and selection only, no song change).
- **FR-004**: The tie rule MUST be written in the piano roll's documentation comment and in this spec.
- **FR-005**: AC-1, AC-2 and AC-3 MUST each have a planted variant per the Clarifications.
- **FR-007**: Each scale run MUST first prove the scale was applied (MG-534's device pixel ratio check) and MUST finish within 600 s.
- **FR-006**: The checks MUST run on the offscreen platform with a timeout, start no process and open no connection.

### Key Entities

- **Dense song**: 16 tracks, 40-character names, 64 notes each, adjacent 1/16 runs.
- **Boundary probe**: two adjacent notes, the boundary's logical x, device pixels around it, the expected note per pixel.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 clipped controls over 4 scales x 2 font sizes on the piano roll screen with the dense song.
- **SC-002**: 0 naming defects and 0 elided names over 4 scales and every workspace page.
- **SC-003**: 12 of 12 boundary clicks (6 per roll) select the note the tie rule names at 125 %.
- **SC-004**: Each of the 3 planted variants is caught by the new check and missed by the passed check.

## Assumptions

- Toolkit scaling on the offscreen platform stands in for native monitors, as in MG-534; real monitors stay owner-pending.
- MG-529's naming rules are unchanged; only the elision rule is added for scaled layouts.
- Stored projects replay unchanged; selection is not stored in projects.
