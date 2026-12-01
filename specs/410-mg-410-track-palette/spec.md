# Feature Specification: MG-410 Track palette

**Feature Branch**: `worktree-agent-a7a892f10ec719927` (spec directory `410-mg-410-track-palette`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-410 Track palette: Generate accessible stable track colors with labels, outline/shape cues and user customization. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Contrast and color-vision simulation; no state encoded only in color. Preserve existing functionality and approved Round 3 decisions."

**Divergence (recorded)**: built with MG-407..MG-409 ahead of the studio shell phase (MG-392..MG-406); a pure model
with no shell dependency. The lead records this divergence. The palette values themselves were designed in MG-312
(docs/round3/design/tokens.json); this feature consumes them and adds no second palette.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: How does the program get the token palette at run time without a second copy? → A: The build embeds the bytes of docs/round3/design/tokens.json into the core library (generated at configure time; a token change triggers a reconfigure). The palette is parsed from those bytes; a test also parses the file on disk and requires identical values.
- Q: How are the contrast and colour-vision numbers shown to be right, not just self-consistent? → A: An independent reference (the MG-312 Python checker) supplies expected values; the core test compares its own computations to those reference numbers (worst pairs, sample contrasts, sample CIELAB views) within 1e-9, and CTest also runs the reference checker over the same file.
- Q: Where is a rejected custom colour reported, and is it persisted? → A: Styling returns the rejection with the measured ratio for the UI to show next to the colour picker; the override itself stays stored in the layer document (MG-409) so it applies again in a theme where it passes. Nothing new is persisted by this feature.
- Q: What ink is used for labels, given theme text tokens do not reach 4.5:1 on every palette colour? → A: Pure black or white, whichever contrasts more with the displayed fill (measured minimum 4.59:1 over all palettes, themes and context blends), instead of theme text tokens which fall to 3.89:1 in the dark theme.
- Q: Do labels count as the non-colour cue for narrow notes? → A: Notes narrower than 24 px keep outline cues only; their full state text remains available from `cuesFor` for the accessible note list (MG-527+). This is recorded as a limitation, not hidden.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every track has a stable, distinguishable colour (Priority: P1)

A musician sees each track in its own colour, and the colour stays the same when tracks are renamed, reordered or
the project is reopened, because it follows the track's stable ID. Colours stay distinguishable on the roll in
light, dark and high-contrast themes, including for people with colour-vision deficiency (as far as simulation can
tell).

**Why this priority**: Colour follows stable track IDs, not ordering (Round 3 decision); acceptance requires contrast
and colour-vision simulation.

**Independent Test**: For many track IDs and every theme, the colour, pattern and label follow the MG-312 rule and
match the reference checker's output; every palette colour has at least 3:1 contrast against both roll canvases and
pairwise separation of at least 15 (CIELAB) under normal, protan, deutan and tritan simulation, with values equal to
the reference checker.

**Acceptance Scenarios**:

1. **Given** a track with stable ID n, **When** its style is requested in any theme, **Then** colour index = n mod 12, pattern = (n div 12) mod 4 and the label is the track number, regardless of name or position.
2. **Given** the design-token palette, **When** the product loads it, **Then** it is exactly the token file's values (no second palette), and a broken token file is refused with a typed error.
3. **Given** each theme, **When** contrast and colour-vision separation are computed, **Then** they meet the thresholds and equal the reference checker's numbers.

---

### User Story 2 - No state is shown only by colour (Priority: P1)

A musician who cannot tell two colours apart can still tell which track a note belongs to (label and pattern), whether
a note is in the active track or context (outline and bracketed label), whether it is locked (badge and dashed
outline), selected (thick outline) or part of a proposal (badge and dashed outline, cross-hatch for removals).

**Why this priority**: Acceptance: no state encoded only in colour (WCAG use of colour, S427).

**Independent Test**: For every combination of note states, the non-colour cue signature (outline, overlay pattern,
label text) differs from every other combination; tracks that share a colour differ by pattern or label.

**Acceptance Scenarios**:

1. **Given** two different note state combinations, **When** their cues are compared without colour, **Then** they differ.
2. **Given** two tracks with the same colour (IDs 12 apart, or a custom duplicate), **When** compared without colour, **Then** their pattern or label differs.
3. **Given** a note wide enough for a label, **When** the roll is drawn, **Then** the note carries its label in ink with at least 4.5:1 contrast against the note's displayed fill.

---

### User Story 3 - Pick my own colour, safely (Priority: P2)

The musician gives a track a custom colour. If the colour is readable on the current theme's roll it is used; if not,
the palette colour is used instead and the musician is told why. Labels and patterns stay, so a custom colour never
removes the non-colour cues.

**Why this priority**: User customisation is in scope; accessibility must not regress.

**Independent Test**: Apply custom colours with high and low contrast in each theme and check use or fallback with
the reported reason; check cues are unchanged.

**Acceptance Scenarios**:

1. **Given** a custom colour with at least 3:1 contrast against both canvases of the theme, **When** styled, **Then** it is used and reported as custom.
2. **Given** a custom colour below 3:1 in a theme, **When** styled in that theme, **Then** the palette colour is used and the result reports the rejection and the measured ratio.
3. **Given** a custom colour, **When** styled, **Then** pattern and label are the same as without it.

---

### Edge Cases

- Track ID 0 (unassigned) and very large IDs: rule still applies (no overflow).
- High-contrast theme uses the dark palette against the high-contrast canvas (MG-312 decision).
- A note too narrow for a label shows outline cues only; the full text is available to the accessible note list (MG-527+).
- Token file missing a palette, with fewer than 12 colours, malformed hex or missing canvas tokens: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The palette MUST be loaded from the design-token file (docs/round3/design/tokens.json) embedded at build time; no colour values may be duplicated in code.
- **FR-002**: Track style MUST follow the token rule: colour index = ID mod 12, pattern index = (ID div 12) mod 4, label = track number; high contrast uses the dark palette.
- **FR-003**: The system MUST compute WCAG 2.2 contrast ratios and colour-vision-deficiency simulations (Machado et al. 2009 severity 1.0, CIELAB ΔE76) with results equal to the reference checker (scripts/design_tokens.py) within 1e-9.
- **FR-004**: Every palette colour MUST have at least 3:1 contrast against each roll canvas of the themes that use it, and pairwise ΔE of at least 15 under normal, protan, deutan and tritan views.
- **FR-005**: Note state cues MUST be non-colour: Selected -> thick outline; Locked or Proposed -> dashed outline; Context (ghost) -> thin outline and label in parentheses; Locked -> badge "L"; Proposed addition -> badge "+"; Proposed removal -> badge "x" and cross-hatch overlay; every state combination MUST have a distinct non-colour signature.
- **FR-006**: Note labels MUST be drawn in black or white ink, whichever contrasts more with the note's displayed fill (blended for context notes), achieving at least 4.5:1; labels appear when the note is at least 24 pixels wide and the row at least 8 pixels high.
- **FR-007**: Custom colours (MG-409 overrides) MUST be used in a theme only if they have at least 3:1 contrast against both canvases of that theme; otherwise the palette colour is used and the rejection with its measured ratio is reported.
- **FR-008**: The system MUST produce a render theme for the MG-407 draw list from the tokens (canvas, alternate rows, grid, text, focus/selection) and the palette, with patterns and labels applied.
- **FR-009**: Loading a token document that lacks or breaks the palette or canvas tokens MUST be refused with a typed error.
- **FR-010**: Everything except Qt painting MUST be Qt-free and build in the core-only configuration.

### Key Entities

- **Track palette**: 12 light colours, 12 dark colours, 4 patterns, canvas pairs per theme, theme colours used by the roll.
- **Track style**: colour, pattern, label, whether a custom colour was applied or rejected (with ratio).
- **Note cues**: outline, overlay pattern, label text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For track IDs 0..10,000 and all three themes, style equals the reference checker's `track_style` in 100% of cases.
- **SC-002**: 100% of palette contrast and ΔE values equal the reference checker within 1e-9; all meet thresholds.
- **SC-003**: 100% of note state combinations have pairwise distinct non-colour signatures.
- **SC-004**: 100% of label ink choices over all palette colours, themes and context/active fills reach at least 4.5:1.
- **SC-005**: 100% of custom-colour cases (accepted and rejected in each theme) produce the expected colour and report.

## Assumptions

- Simulation does not replace people with colour-vision deficiency; none were consulted (as in MG-312).
- The high-contrast theme's 7:1 text target (MG-312) is for theme text pairs; note labels on coloured notes reach 4.5:1 (measured minimum reported), and Windows contrast themes override app colours with system colours (S395).
- Proposal states are defined and tested here; drawing proposal overlays arrives with the preview features (MG-411+).
- Sources: S427 (WCAG 2.2 Understanding 1.4.1 Use of Color), S388 (WCAG 2.2), S390 (Okabe and Ito), S391 (Machado et al. 2009).
