# Feature Specification: Round 4 accessibility gate

**Feature Branch**: `608-mg-608-round-4-accessibility-gate` (spec directory; work happens on the agent worktree branch)

**Created**: 2026-12-02

**Status**: Draft

**Input**: Plan entry MG-608 in docs/round4/round4-plan.md: "Keyboard, screen reader naming, contrast and focus for
every new and moved surface. Acceptance: Automated gate green; owner Narrator checks listed pending." Lead brief
2026-12-02 lists the surfaces (start screen, Connect Claude dialog, local model offer, connection status and fallback,
AI song flow, contextual AI actions, AI activity view, Studio pages Create/Edit/Arrange/Review, Panels tab with its
anchors and help headers, command palette, Settings window, level switch, guided tour, the MG-611 tools checkbox and
the Roles panel cost note), asks to reuse and extend the MG-541 gate and its checkers, and to fix real findings in code.

## Context

The MG-541 gate checks the studio's main window (both shells, both levels, every page): keyboard traps, Space on
buttons, accessible names, colour-only status and token contrast. Round 4 added dialogs and windows (start screen,
Connect Claude, local model offer, command palette, Settings window, guided tour) and new or moved panels that the
MG-541 scan does not reach, because it scans only the main window. This feature extends the gate to every Round 4
surface and records the result, with owner checks listed as pending.

## Clarifications

### Session 2026-12-02

Resolved autonomously with reversible documented defaults (owner rule: work autonomously; no questions held).

- Q: Should the new checks extend the MG-541 test or live in a new test? → A: A new Round 4 test executable that reuses
  the MG-541 helpers (naming scan, trap logic, token palette and contrast functions); the MG-541 test stays unchanged
  so its recorded counts remain comparable.
- Q: What counts as an "input control" needing a description? → A: Line edits, plain/rich text edits, spin boxes,
  combo boxes, list and tree views, and check boxes; buttons need a name only.
- Q: How is reading order judged? → A: For dialogs and the command palette only: consecutive Tab stops may not move to
  a control whose top edge is more than one row (24 px) above the previous one, except the wrap from last to first;
  panels inside the main window use reachability and traps only (multi-column layouts make row order ambiguous).
- Q: Is an Axe.Windows or Accessibility Insights scan run? → A: Not by this feature (it needs a tool download the owner
  must approve); it is listed as an owner-available check, pending.
- Q: Which theme state is used for contrast? → A: The application token palette of each theme (light, dark, high
  contrast) applied to the whole application, then each surface's widgets' own resolved palette roles are measured.

## User Scenarios & Testing *(mandatory)*

Actors: a person who uses the keyboard only, a person who uses a screen reader, a person who needs strong contrast;
the owner who reviews the gate.

### User Story 1 - Every Round 4 surface can be used with the keyboard alone (Priority: P1)

A keyboard user opens each Round 4 surface; focus starts on its documented default control; Tab and Shift+Tab reach
every control on the surface and never trap; the order follows the reading order of the surface.

**Why this priority**: The AI-first entry points are useless to a keyboard user if a control cannot be reached.

**Independent Test**: For each surface the gate lists unreachable controls, traps, wrong initial focus and
out-of-order steps; all counts are zero.

**Acceptance Scenarios**:

1. **Given** a Round 4 dialog opens, **When** nothing else is pressed, **Then** focus is on its documented default
   control.
2. **Given** focus on any control of a surface, **When** Tab or Shift+Tab is pressed, **Then** focus moves to another
   control of the surface (no trap), and repeated Tab visits every focusable control of the surface.
3. **Given** a dialog's Tab sequence, **When** it is compared with the visual reading order, **Then** no step jumps
   back to an earlier row of the dialog except the wrap from the last control to the first.

### User Story 2 - A screen reader can name and explain every control (Priority: P1)

Every actionable control on each Round 4 surface has a spoken name that passes the MG-529 naming rules, and every
input control (text fields, spin boxes, lists, check boxes, combo boxes) also exposes a description that says what it
is for.

**Why this priority**: Unnamed or unexplained controls block screen-reader users from connecting and composing.

**Independent Test**: The gate reports naming and description defects per surface; all counts are zero.

**Acceptance Scenarios**:

1. **Given** a Round 4 surface, **When** the naming scan runs, **Then** no defect is reported.
2. **Given** an input control on a Round 4 surface, **When** its exposed description is read, **Then** it is not empty.

### User Story 3 - Text and controls keep their contrast in every theme (Priority: P1)

In the light, dark and high-contrast themes, the text of every visible label, button and input on each Round 4
surface meets the 4.5:1 design target against its own background, and the token audit stays green.

**Why this priority**: New surfaces must not regress the contrast guarantees of Round 3.

**Independent Test**: The gate computes per-widget text contrast on every surface in the three themes; 0 failing.

**Acceptance Scenarios**:

1. **Given** a theme, **When** a Round 4 surface is shown, **Then** each visible enabled text-bearing widget's text
   colour against its background is at least 4.5:1.

### User Story 4 - The owner sees what remains for people (Priority: P2)

The gate report lists the automated results per surface and the owner checks (Narrator journeys over the Round 4
surfaces, high-contrast walk-through, optional Accessibility Insights / Axe.Windows scan) as pending, never as passed.

**Why this priority**: The acceptance requires owner Narrator checks to stay pending and visible.

**Independent Test**: A checker rejects the report if a surface is missing, an owner row is not pending, or an
unsupported accessibility claim appears.

### Edge Cases

- A control hidden by the current level or state is not required to be reachable; the gate scans each surface in the
  state named for it (for example the Advanced section collapsed, the fallback announcement shown).
- Disabled controls are not required in the Tab sequence and are excluded from contrast (exempt, as in MG-533).
- Native file dialogs and custom-drawn canvases are outside the scan (MG-541 limitation, unchanged).
- A finding that cannot be fixed in this feature is listed with its owner, never hidden; the acceptance needs zero.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST cover the 15 surfaces named in the input, scanned as 18 surface ids (the four Studio pages separately; the tools checkbox and the Roles cost note separately), each opened in a named state.
- **FR-002**: For each surface the gate MUST check: initial focus (dialogs and windows), Tab reachability of every
  visible enabled focusable control, no traps, reading order (dialogs), names (MG-529 scan), descriptions of input
  controls, and per-widget text contrast in light, dark and high contrast.
- **FR-003**: Findings MUST be fixed in the studio code; tests MUST keep them fixed.
- **FR-004**: The existing MG-541 checks MUST keep passing unchanged.
- **FR-005**: A report MUST list each surface with its automated result and counts, the owner checks as pending, and
  the limitations; a checker MUST keep it consistent with the surfaces the gate scans and free of unsupported claims.
- **FR-006**: No human or screen-reader result MUST be reported; automation is labelled as automation.

### Key Entities

- **Surface**: id, how it is opened, its state, default focus control, controls scanned.
- **Finding**: surface, rule (unreachable, trap, focus.initial, order, name.*, desc.missing, contrast), control path.

## Success Criteria *(mandatory)*

- **SC-001**: 18 of 18 surface ids (15 named surfaces) scanned; 0 findings across all rules.
- **SC-002**: Every finding of the first (red) run is fixed in code and listed in the report.
- **SC-003**: The MG-541 gate, naming, focus and first-run accessibility tests still pass.
- **SC-004**: Owner checks: 3 rows listed, all pending.

## Assumptions

- Offscreen Qt platform with pinned system preferences, as in MG-541; windows are never shown on the owner's screen.
- Providers are not contacted; dialogs that need a provider state get it from mocks or are opened directly.
- WCAG 2.2 values are design targets for a desktop studio; no conformance statement is made.
- Non-goals: Narrator speech, Windows contrast themes, custom canvases (owner or later features).
