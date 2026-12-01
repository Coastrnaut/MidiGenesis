# Feature Specification: MG-535 Resizable text

**Feature Branch**: `535-mg-535-resizable-text`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-535 Resizable text: Support system text size and content wrapping. Acceptance: Prompt, notices and save status remain legible."

**Dependency and coordination**: MG-534 (DPI scaling) is done by a concurrent agent; this feature does not change display scaling, pixel ratios or DPI code. It changes only the text size and how text containers grow and wrap. Windows "Text size" (Settings > Accessibility, 100 % to 225 %) enlarges text only for frameworks that support it; for classic desktop programs it reaches menus, icons and toolbars only, so the studio must apply it itself.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults. No owner blocker; a person's review at 200 % stays with MG-540.

- Q: Should the studio follow Windows by default or start at 100 %? → A: Follow Windows by default (preference 0); a fixed size overrides it.
- Q: Which notices must be legible? → A: The current status bar notice (the studio's notice line) and the save status; a notice longer than the bar is exposed in full as the bar's tooltip and accessible description rather than wrapped into the single-line bar.
- Q: Does the menu need keyboard shortcuts? → A: No new shortcuts (Ctrl+= and Ctrl+- already zoom the piano roll); menu access keys only, which keeps the keyboard map free of conflicts.
- Q: Where is the preference stored and when? → A: In the studio's per-user settings file under `ui/textScale`, written immediately on change (not only on Save layout).
- Q: How is legibility demonstrated? → A: Font-metric checks in an offscreen test at 100, 150, 200 and 225 %: no clipped text in the status bar and the composition wizard, the prompt's visible height at least 3 line spacings, the save status text width within its box.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio follows my Windows text size (Priority: P1)

A person with low vision has set Windows text size to 150 %. When they open the studio, its text is 150 % of the normal size without any extra step. If they want a different size only for the studio, View > Text size offers 100 %, 125 %, 150 %, 175 %, 200 % and 225 %, or "Follow Windows text size". The choice applies at once and is remembered the next time.

**Why this priority**: Without it, text in the studio stays small whatever the person set in Windows (WCAG 1.4.4 via checklist A11Y-19).

**Independent Test**: With the Windows value replaced by a test value of 150 %, a new studio window uses 1.5 times the base text size; choosing 200 % in the menu changes it at once; a new window starts at 200 %; choosing "Follow Windows" returns to the Windows value.

**Acceptance Scenarios**:

1. **Given** no studio preference and Windows at 150 %, **When** the studio opens, **Then** text is 150 % of the base size and "Follow Windows text size (150 %)" is checked.
2. **Given** the person picks 200 %, **When** the studio is reopened, **Then** text is 200 % and the 200 % entry is checked.
3. **Given** an out-of-range stored value (for example 400), **When** the studio opens, **Then** it is clamped to 225 %.

---

### User Story 2 - Prompt, notices and save status stay legible (Priority: P1)

At every text size from 100 % to 225 %, the person can read the composition prompt while typing (it wraps and shows at least 3 lines), the save status in full, and the current notice in the status bar. A notice longer than the status bar is available in full as the status bar's tooltip and accessible description.

**Why this priority**: These are the texts the acceptance names: losing the save status or a notice at large text hides whether work is safe.

**Independent Test**: At 100 %, 150 %, 200 % and 225 % on a 1280 x 800 window, a scan finds no clipped text in the status bar (save status and a short notice) or in the composition wizard; the prompt shows at least 3 lines; a long notice is the status bar's tooltip and description.

**Acceptance Scenarios**:

1. **Given** 225 % text, **When** the save status says "Saved version 12", **Then** its whole text fits its box.
2. **Given** 200 % text, **When** the wizard opens, **Then** no label in it is clipped and the prompt shows at least 3 lines.
3. **Given** any size, **When** a notice longer than the bar is shown, **Then** its full text is the tooltip and the accessible description of the status bar.

### Edge Cases

- Windows has no text size value (older systems, other platforms): 100 %.
- A stored preference outside 100..225 is clamped; 0 means follow Windows.
- Widgets with their own fixed font (the piano keyboard's row labels) keep their size; they are drawn inside fixed-height rows and are not part of the acceptance set.
- Text views with a fixed maximum height (workbench diagnostics, lane summaries) keep scrolling; they are not clipped, only shorter.
- Changing Windows text size while the studio is running is picked up the next time the studio starts or when "Follow Windows" is chosen again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST scale its text to the Windows text size percentage (100..225) by default.
- **FR-002**: View > Text size MUST offer "Follow Windows text size (N %)" and fixed 100, 125, 150, 175, 200 and 225 %, as exclusive checkable entries reachable by keyboard (access keys).
- **FR-003**: The choice MUST apply at once and be stored at once as a per-user preference (never song or workspace data); a new window MUST restore it; out-of-range values MUST be clamped.
- **FR-004**: The composition prompt MUST wrap at the widget width and show at least 3 lines at every size.
- **FR-005**: The save status MUST show its full text at every size.
- **FR-006**: The status bar MUST expose the current notice in full as its tooltip and accessible description, and a short notice MUST fit the bar at every size on a 1280-pixel-wide window.
- **FR-007**: A reusable check MUST report text that does not fit its widget (label wider or taller than its box, wrapped label taller than its height, text view with less than one visible line).

### Non-functional requirements

- **NFR-001**: No change to DPI scaling, song data, playback or network; GUI layer only.
- **NFR-002**: Keyboard map, naming scan and existing studio tests stay green; new menu entries have unique access keys and appear in the keyboard reference.

### Key Entities

- **Text size preference**: 0 (follow Windows) or a percentage 100..225; per user.

### Non-goals

- Per-panel text sizes, zooming the piano roll or timeline drawings, live reaction to a Windows change while running, a manual review at 200 % by a person (MG-540).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At 4 sizes (100, 150, 200, 225 %), 0 clipped texts among the status bar, save status and composition wizard.
- **SC-002**: The prompt shows at least 3 lines at all 4 sizes.
- **SC-003**: The preference survives a restart in 100 % of test runs, and the default follows the Windows value.

## Assumptions

- The Windows text size is read from the per-user accessibility setting; reading it never needs network or elevated rights.
- Text size is applied as the application font; widgets with explicit fonts keep them.
- Automated checks measure font metrics on the offscreen platform; they are not screen captures or a person's judgement.
