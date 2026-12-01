# Feature Specification: MG-541 Accessibility gate

**Feature Branch**: `541-mg-541-accessibility-gate`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-541 Accessibility gate: Run automated and owner-available accessibility checks in both modes. Acceptance: No critical keyboard traps, color-only status or false compliance claim."

**Dependency and divergence**: Depends on MG-540 (owner walkthrough scripts) and closes the accessibility phase
MG-527..MG-541. "Both modes" means both shells of the studio: the classic window (default) and the Studio 2.0 shell.
The owner accessibility walkthrough (MG-540 NR/HC scripts, MG-315 A3..A6, A8) is owner-only real validation: the gate
lists it as pending and never reports a result for it.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. Owner blocker by design:
the owner accessibility walkthrough.

- Q: Which surfaces does the keyboard-trap scan cover? → A: The main window of each shell with its default layout, every dock raised in turn, and in the Studio 2.0 shell every workspace page shown in turn; dialogs keep their own MG-528 tests.
- Q: Where is Space-to-press enforced? → A: Once for the whole application while a studio window exists (one guard installed by the window), replacing the Compose-page-only filter from MG-539; it applies to push, tool, check and radio buttons that are enabled and focused, and to nothing else.
- Q: Which text does the claims checker scan? → A: All Markdown under docs/ and the root README, the specs of MG-527..MG-541, and translatable strings (`tr("...")`) in src/gui; archived plans and fixtures are excluded, the forbidden-claims sections that define the patterns are exempt.
- Q: What counts as critical? → A: A keyboard trap, a button that does not receive Space, a colour-only cue pair, a failing contrast row, a critical naming defect, or an unsupported claim; anything else is advisory and listed in the gate report.
- Q: Does this feature change the MG-315 A1..A8 results? → A: No; the gate report cites the automated results (A1, A2, A7) by test name and keeps the owner rows pending.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nobody gets stuck with the keyboard (Priority: P1)

A keyboard or screen-reader user can always move focus away from any control in either shell with Tab or Shift+Tab,
and Space presses whichever button has focus instead of starting playback.

**Why this priority**: A keyboard trap blocks all further work (WCAG 2.1.2 as a design target); MG-539 found Space on a
focused button starting playback instead of pressing the button.

**Independent Test**: In each shell, every visible focusable control is focused in turn; Tab and Shift+Tab must each
move focus elsewhere; Space on every focused button must be delivered to the button.

**Acceptance Scenarios**:

1. **Given** either shell with its default layout, **When** each focusable control is focused and Tab is pressed, **Then** focus leaves the control; the same for Shift+Tab.
2. **Given** a focused button anywhere in the studio, **When** Space is pressed, **Then** the button is pressed and Play/Pause does not run; **Given** focus on a control that is not a button, **Then** Space still runs Play/Pause.

---

### User Story 2 - No status is told by colour alone (Priority: P1)

Locks, proposal states and layers are told apart by outline, pattern or text in the light, dark and high-contrast
themes; theme text and boundaries meet the contrast design targets; every interactive control has a spoken name.

**Independent Test**: The gate runs the non-colour cue audit for all three themes, the token contrast audit for all
three themes and the naming scan in both shells, each with zero critical findings.

---

### User Story 3 - No false compliance claim (Priority: P1)

No document, record or user-visible text claims conformance, full accessibility or a screen-reader result that was not
observed. The gate report lists automated results with their class and the owner checks as pending.

**Independent Test**: A claims checker scans the documentation and the studio's user-visible strings and rejects
unsupported claims; a negative self-test proves it catches each pattern class.

### Edge Cases

- A control that legitimately uses Tab inside (none expected after MG-528) must still let Shift+Tab or Escape out; any exception is listed by name and is a finding unless documented.
- Hidden controls (other workspaces, closed docks) are scanned after their page or dock is shown, as in MG-529.
- A sentence that negates a claim ("not a conformance claim") is allowed.
- An owner-available check whose tool is absent (Narrator unavailable, FastPass not installed) is reported "not performed (reason)", never pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST scan both shells for keyboard traps: every visible, enabled, Tab-focusable control must lose focus on Tab and on Shift+Tab; a control that keeps focus is a critical finding.
- **FR-002**: Space on a focused button (push, tool, check or radio button) MUST press that button in every window of the studio, and MUST NOT run Play/Pause; with focus elsewhere Space MUST keep running Play/Pause.
- **FR-003**: The gate MUST run the non-colour cue audit (MG-532) for light, dark and high contrast and report zero colour-only pairs.
- **FR-004**: The gate MUST run the theme contrast audit (MG-533) for light, dark and high contrast and report zero failing text or non-text rows.
- **FR-005**: The gate MUST run the accessible naming scan (MG-529) in both shells with zero critical defects.
- **FR-006**: A claims checker MUST scan documentation (docs, README, specs of the accessibility phase) and the studio's translatable user-visible strings for unsupported compliance, conformance, full-accessibility or verification claims and reject any not negated; it MUST have a negative self-test.
- **FR-007**: A gate report MUST list each automated check with its result, class and evidence location for both shells, and list the owner-available checks (MG-540 NR1..NR5, HC1..HC3; MG-315 A3..A6, A8) as pending with how to run them.
- **FR-008**: Any critical finding MUST fail the gate test; fixes go to the owning code with the finding in the evidence.

### Non-functional requirements

- **NFR-001**: The gate runs offline on the offscreen platform with pinned system preferences; no network.
- **NFR-002**: The gate report contains no owner or human result; automated results are labelled automated.

### Key Entities

- **Gate finding**: check, shell, control path, severity (critical | advisory), detail.
- **Gate row**: check, shell, result (pass | fail | pending | not performed (reason)), evidence class, evidence location.

### Non-goals

- A conformance statement. Running Narrator or other assistive technology automatically. Fixing advisory findings that are not critical (listed instead).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 keyboard traps in both shells.
- **SC-002**: 100% of buttons in both shells receive Space; Space still reaches Play/Pause from a non-button control.
- **SC-003**: 0 colour-only cue pairs and 0 failing contrast rows in 3 themes; 0 critical naming defects in 2 shells.
- **SC-004**: 0 unsupported claims in the scanned text; the negative self-test detects every planted claim class.

## Assumptions

- The default layout of each shell plus every raised dock tab and every Studio 2.0 workspace page is the scanned surface; dialogs are covered by their own feature tests (MG-528/529).
- "Critical" keyboard trap means focus cannot leave a control with Tab or Shift+Tab.
