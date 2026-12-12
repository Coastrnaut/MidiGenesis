# Feature Specification: Keyboard journeys, focus, small window and large font

**Feature Branch**: `round8/mg-1074-1077-taskpaths` (group G17; spec folder
`specs/1076-mg-1076-keyboard-journeys-focus-small-window`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1076 (Round 8, handle F23-3, group G17, wave 3). Plan entry "MG-1076 — F23-3" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F23 and §6 R8F23-AC03 (keyboard) and R8F23-AC04
(layout). Predecessor MG-1075 (develop-idea path). Builds on MG-568 (keyboard journey), MG-402 (responsive layout),
MG-535 (text size) and MG-528 (focus traversal), whose results stay unchanged.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default (no blocking questions).

- Q: What is a page's "primary next control" for focus recovery? → A: The page's default button when it is visible and
  enabled (the Compose page's named next action or Create song; the Develop idea panel's Add bass and drums, or Make a
  new proposal after a stale refusal); otherwise the next visible enabled control in the page's Tab order.
- Q: Which shell is in scope? → A: The Studio 2.0 shell only, where the two new paths live; the classic shell keeps its
  MG-568 behaviour unchanged.
- Q: How is the text size set in the layout checks? → A: Through the existing View > Text size preference (MG-535) at
  100%, 150% and 200%, applied before the window is laid out; display scale stays covered by MG-402.
- Q: Are windows smaller than 1280 x 720 in scope? → A: No; 1280 x 720 is the smallest guaranteed window (MG-402).
  Smaller windows are recorded as out of scope in the report, not tested.
- Q: Where is the report written? → A: As JSON (`midigenesis.access_report/1`) to the path in the environment variable
  `MG_ACCESS_REPORT` when set; nothing is written otherwise.

## User Scenarios & Testing *(mandatory)*

The users are people who work with the keyboard only, people who use a small screen, and people who use large text.

### User Story 1 - The new task paths work with the keyboard only (Priority: P1)

A keyboard-only person makes a first song and exports it (MG-1074 path), and imports an idea, locks it, adds bass and
drums, accepts and undoes (MG-1075 path), without a pointer. Every control on those paths has an accessible name equal
to its visible text.

**Why this priority**: R8F23-AC03 "core tasks keyboard only"; the two new paths have no keyboard journey yet.

**Independent Test**: an offscreen run drives both paths with key events only (Tab, Shift+Tab, Space, Enter, Escape, Ctrl+Enter,
Ctrl+Z, Ctrl+1..Ctrl+5 and menu access keys with arrow keys); a pointer-event counter stays 0; each step records the focused control's object name and accessible name.

**Acceptance Scenarios**:

1. **Given** a new window, **When** the first-song path is driven with keys only, **Then** it ends with an exported file
   and every step reached its control through the keyboard.
2. **Given** a new window, **When** the develop-idea path is driven with keys only (including the inspector's Lock track
   control and the panel's Lock hook), **Then** it ends with the accepted and then undone proposal.
3. **Given** any control used on these paths, **Then** its accessible name is non-empty and equals its visible text
   (without the access-key ampersand), or the documented name for a list.

---

### User Story 2 - Focus is never lost (Priority: P1)

When the focused control disappears or a context changes, keyboard focus moves to a sensible visible control instead of
going nowhere.

**Why this priority**: the negative case of R8F23-AC03 "focus loss tested"; lost focus strands keyboard users.

**Independent Test**: five focus-loss cases are triggered with keys only; after each, the focused widget exists, is
visible, is enabled and lies inside the active window, and it is the documented recovery target.

**Acceptance Scenarios**:

1. **Given** focus on a control that a state change hides (Export MIDI after a new brief, Accept after accepting),
   **Then** focus moves to the page's primary next control.
2. **Given** a dialog opened from a control, **When** it closes (accepted or cancelled), **Then** focus returns to the
   control that opened it.
3. **Given** a workspace switch by key, **Then** focus is on the new page's first control in Tab order.
4. **Given** a compose job finishes while focus is in the description, **Then** focus stays in the description.
5. **Given** a panel area is folded while focus is inside it, **Then** focus moves to the centre editor of the page.

---

### User Story 3 - Small window and large text keep critical controls usable (Priority: P2)

At the smallest guaranteed window (1280 x 720) with the text size at 150% and 200%, in every workspace at both levels,
every critical control (including the new Export MIDI and Develop idea controls) is visible, inside the window and not
clipped; switching workspaces, levels and panels keeps this true.

**Why this priority**: R8F23-AC04; the new controls must not disappear at large text sizes.

**Independent Test**: for each text size x workspace x level, the window at 1280 x 720 is checked control by control;
the layout report lists each control's result.

**Acceptance Scenarios**:

1. **Given** 1280 x 720 and text size 200%, **When** each workspace and level is shown, **Then** each critical control
   is visible, inside the window and unclipped, or reachable in a scroll area that scrolls it fully into view when it
   gets focus.
2. **Given** a panel fold and unfold by key at that size, **Then** the same holds afterwards.

---

### User Story 4 - An honest accessibility report (Priority: P3)

The runs write one report of the keyboard steps, focus-loss cases and layout checks, stating that the evidence is
automated on the offscreen platform and that screen readers and other assistive technology were not evaluated.

**Why this priority**: R8F23-AC04 negative case "assistive tech unverified if absent".

**Independent Test**: the report is parsed; every case is present; assistive technology and the manual keyboard
review read "not evaluated".

**Acceptance Scenarios**:

1. **Given** a run, **Then** the report has a result per journey step, per focus case and per layout cell, and the
   fields `assistive_technology` and `manual_review` read "not evaluated".

### Edge Cases

- A control is disabled at the step where it is needed: the step fails with "disabled", it is never skipped silently.
- A modal dialog is open when focus would be recovered: recovery waits until the dialog closes (the dialog keeps focus).
- The recovery target itself is hidden: the next visible control in Tab order of the same page is used; never null.
- Platform fonts differ (Linux, macOS dev builds): the layout cells are checked with the platform's default font; the
  report names the font family and point size used.
- A critical control lives in a scroll area: it counts as reachable only if focusing it scrolls it fully into view.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both new task paths (first song with export; develop idea) MUST be completable with key events only, and
  each step MUST be reachable from the previous one without a pointer.
- **FR-002**: Every control used on those paths MUST have a non-empty accessible name equal to its visible text (access
  key removed), or the documented name for lists and text areas.
- **FR-003**: In the Studio 2.0 shell, when the focused control is hidden or disabled by a state change, focus MUST
  move to the page's primary next control (its visible, enabled default button), else the next visible enabled control in Tab order of the same page; focus MUST never be null or on a
  hidden widget while the window is active.
- **FR-004**: A dialog MUST return focus to its opener on close; a workspace switch MUST focus the new page's first
  control; a finished job MUST not move focus; folding an area that holds focus MUST move focus to the page's centre
  editor.
- **FR-005**: The critical-control list for the Compose workspace MUST include the Develop idea panel's Import and Add
  bass and drums controls (present in every state); a separate state-dependent list MUST name Export MIDI (after a song
  is created), Lock hook (after an idea is imported) and Accept (while a proposal is pending), each checked once its
  state is reached; every critical control MUST be visible, inside the window
  and unclipped at 1280 x 720 with text size 100%, 150% and 200% in every workspace and level (or fully scrolled into
  view on focus when inside a scroll area).
- **FR-006**: The inspector's Lock track and Unlock track controls MUST be reachable by Tab from the track selection
  and carry accessible names.
- **FR-007**: The runs MUST write one report (journey steps, focus cases, layout cells with font family and size) with
  `assistive_technology` and `manual_review` "not evaluated"; no claim of screen-reader support is made. The report is
  JSON written to the path in `MG_ACCESS_REPORT` when set and lists windows below 1280 x 720 as out of scope.
- **FR-008**: The existing MG-568, MG-402 and MG-535 test results MUST stay unchanged.

### Key Entities

- **Journey step**: path id, step id, key sent, focused object name, accessible name, outcome.
- **Focus case**: case id, trigger, expected target, actual target, outcome.
- **Layout cell**: text size, workspace, level, control, visible, inside, unclipped, outcome.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both new paths complete with 0 pointer events.
- **SC-002**: 5 of 5 focus-loss cases end on the documented visible target; 0 cases with no focus.
- **SC-003**: 100% of critical controls pass in all 3 text sizes x 5 workspaces x 2 levels at 1280 x 720.
- **SC-004**: 100% of reports state assistive technology and manual review as "not evaluated".

## Assumptions

- Evidence is automated on the offscreen platform; real screen readers (Narrator, Orca, VoiceOver) and a person's manual
  keyboard review are not evaluated here (MG-1095 or later).
- Text size uses the MG-535 mechanism (application font scaling); display scale (DPI) stays covered by MG-402.
- The MG-568 failure register is not changed by this feature; the new journeys live in their own test.
