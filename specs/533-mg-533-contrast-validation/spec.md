# Feature Specification: MG-533 Contrast validation

**Feature Branch**: `533-mg-533-contrast-validation`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-533 Contrast validation: Apply 4.5:1 normal text and 3:1 relevant nontext targets where applicable as design targets. Acceptance: Theme contrast audit; exceptions documented; no blanket WCAG compliance claim."

**Dependency and context**: Depends on MG-532. The MG-312 design tokens already define light, dark and high-contrast
colours whose pairs pass a token checker. The studio window, however, applies its own colours when the user picks a
theme: the light theme is the toolkit's default palette, and the dark and high-contrast themes set only some colour
roles, leaving the rest (alternate rows, tooltips, placeholder text, links, frames) at light-theme values. Nobody has
measured what the studio actually shows. Colours are per-user presentation; the song is never touched.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker.

- Q: Does the light theme also move from the toolkit default to the tokens? → A: Yes. All three themes are built from the token file the same way, so one rule covers them; the toolkit default placeholder text (half-transparent text, about 3.5:1) would otherwise fail. Reversible: the token values are MG-312's.
- Q: Which token feeds the focus/selection indicator role? → A: The studio's custom canvases draw their 2 px focus outline in the palette's highlight role (MG-528), so the highlight role takes the `focus` token and highlighted text the `textOnAccent` token, instead of the pale `selection` token, which would be about 1.2:1 against white as a focus indicator. Recorded in the audit as a documented mapping difference from the token file's Qt table.
- Q: Which colour group is audited? → A: The active (normal) group for every role; the disabled group's text roles are listed as exempt with their ratio printed for information.
- Q: Where is the audit document and how is drift detected? → A: `docs/round3/ux/contrast-audit.md`; a GUI test applies each theme to a studio window, recomputes every row and compares the table text exactly (ratios to 2 decimals).
- Q: What wording is forbidden? → A: Any claim that the studio "conforms to", "complies with" or "meets" WCAG; the test scans the document for those phrases.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Readable text in every theme (Priority: P1)

A musician with low vision picks the dark or high-contrast theme and can read every text the studio draws: labels,
input text, list rows (also alternate rows), tooltips, placeholders, links and selected items.

**Why this priority**: Text below 4.5:1 is hard to read for many people (WCAG 1.4.3 as a design target).

**Independent Test**: Apply each theme to the studio window, read the colours the window actually uses for each
text role and its background, and compute the contrast ratio; every audited text pair reaches 4.5:1.

**Acceptance Scenarios**:

1. **Given** the dark theme, **When** a list shows alternate rows, **Then** the text on the alternate row background is at least 4.5:1.
2. **Given** any theme, **When** a tooltip or placeholder is shown, **Then** its text is at least 4.5:1 against its background.

---

### User Story 2 - Visible focus, selection and boundaries (Priority: P1)

The focus outline, the selection highlight and control borders stand out from their surroundings by at least 3:1 in
every theme, also on the custom piano-roll and timeline canvases.

**Independent Test**: The same audit over the nontext pairs.

---

### User Story 3 - An honest, current audit document (Priority: P2)

The project keeps a contrast audit listing every audited pair per theme with its measured ratio and target, and the
documented exceptions with reasons. A test fails when the document and the live studio differ. The document states
that these are design targets and makes no claim of WCAG conformance.

### Edge Cases

- Disabled text is exempt (inactive controls) and listed as an exception; it must not carry meaning.
- Ghost (context) notes in the piano roll are dimmed on purpose; they are cued by outline and label (MG-532), listed as an exception.
- When a Windows contrast theme is active, its system colours take precedence (MG-312); this is documented, not measured.
- Native system dialogs are drawn by Windows and are outside the audit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio themes MUST take their colours from the MG-312 design tokens for every colour role the audit covers, so no role keeps a light-theme value in a dark theme.
- **FR-002**: An audit MUST read the colours the studio window actually uses after a theme is applied and compute WCAG 2.2 contrast ratios for: window text, input text, alternate-row text, button text, selected text, tooltip text, placeholder text, links (text, 4.5:1); focus/selection indicator against base and window, control borders against window and base (nontext, 3:1); and the custom canvases' text, grid and focus colours (4.5:1 and 3:1).
- **FR-003**: Every non-exempt pair MUST meet its target in the light, dark and high-contrast themes.
- **FR-004**: Exceptions MUST be listed with their reason (disabled text, dimmed context notes, Windows contrast themes, native dialogs).
- **FR-005**: A document MUST list each theme's pairs, measured ratio, target and pass, plus the exceptions; a test MUST fail when it differs from the live audit.
- **FR-006**: The document and evidence MUST NOT claim WCAG conformance; the targets are design targets.

### Non-functional requirements

- **NFR-001**: No song change, no network; the piano-roll module is read, not edited.
- **NFR-002**: Existing theme behaviour (high contrast is black with white/yellow text) is kept.

### Key Entities

- **Contrast pair**: theme, foreground role, background role, kind (text, nontext, exempt), measured ratio, target, pass.

### Non-goals

- Changing the token values (MG-312 owns them). Text size (MG-535). DPI (MG-534).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 audited non-exempt pairs below target in all 3 themes.
- **SC-002**: The audit document matches the live audit in 100% of rows.
- **SC-003**: 0 occurrences of a conformance claim in the audit document.

## Assumptions

- Ratios use the WCAG 2.2 relative-luminance formula, unrounded (4.499 fails 4.5).
- Fusion style frames are drawn from the palette's border roles; the audit covers the roles, not every pixel the style draws.
