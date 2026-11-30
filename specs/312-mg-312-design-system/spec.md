# Feature Specification: MG-312 Design system

**Feature Branch**: `worktree-agent-ac0778c3a71955abc` (spec directory `312-mg-312-design-system`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-312 Design system: Specify design tokens for typography, spacing, control sizes, light/dark/high-contrast themes, colors including a color-blind-safe track palette keyed by stable track ID, original icon assets and status language. Acceptance: computed WCAG contrast ratios for every text/background token pair (>=4.5:1 normal text, >=3:1 large text and UI components) checked by a script; token inventory as JSON consumable by Qt later; use original visual assets."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: Where do the tokens live and in what form? → A: `docs/round3/design/tokens.json` (schema 1) is the single source; `docs/round3/design/design-system.md` has hand-written rules plus a generated contrast table between `<!-- contrast:begin -->` and `<!-- contrast:end -->`, checked for freshness; icons in `docs/round3/design/icons/*.svg`.
- Q: Which contrast formula and thresholds? → A: WCAG 2.2 relative luminance (sRGB linearisation threshold 0.04045, weights 0.2126/0.7152/0.0722) and (L1+0.05)/(L2+0.05), computed with full precision and compared without rounding; text 4.5, large-text 3.0, ui 3.0; in the high-contrast theme text pairs need 7.0 (Windows contrast-theme guidance, S395) and ui pairs 4.5.
- Q: How is colour-vision deficiency checked? → A: Machado et al. 2009 severity-1.0 matrices (S391) applied to linearised sRGB, clamped, converted to CIELAB (D65); minimum pairwise ΔE76 ≥ 15 for all 12 palette colours in each of normal, protan, deutan, tritan; palette contrast ≥ 3:1 against every roll canvas token of the theme.
- Q: What palette does high contrast use? → A: The dark palette, checked against the high-contrast canvas; patterns and labels are mandatory in every theme.
- Q: What makes an icon "original"? → A: Hand-written path data on a 16x16 viewBox, `fill`/`stroke` only `currentColor` or `none`, no `<image>`, no `href`/`xlink:href`, no fonts or text glyphs, a `<title>`; listed in tokens.json with its meaning.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Readable in every theme (Priority: P1)

A musician switches between light, dark and high-contrast themes. Every piece of text and every control boundary
stays readable because every foreground/background pair that the design allows has a computed contrast ratio above
the target.

**Why this priority**: Contrast failures are the most common accessibility defect and the acceptance criterion.

**Independent Test**: the token checker computes the WCAG contrast ratio for every declared pair in every theme and
fails any pair below its threshold (normal text 4.5:1, large text 3:1, UI component 3:1, high-contrast text 7:1).

**Acceptance Scenarios**:

1. **Given** the token inventory, **When** the checker runs, **Then** it prints every pair with its computed ratio and all pass.
2. **Given** a text colour is changed to a low-contrast value, **When** the checker runs, **Then** it fails naming theme, pair and ratio.
3. **Given** a theme lacks a token that another theme defines, **When** the checker runs, **Then** it fails.

---

### User Story 2 - Tracks are told apart without relying on colour (Priority: P1)

Each track gets a colour from a 12-colour palette chosen by its stable track ID (not its position), plus a number
label and a pattern; the palette stays distinguishable for common colour-vision deficiencies and against the roll
background in light and dark themes.

**Independent Test**: the checker verifies each palette colour against the roll canvas (3:1), the minimum pairwise
colour difference under normal vision and simulated protan, deutan and tritan vision, that the ID-to-colour rule
is stable (same ID same colour after reordering) and that every palette entry has a pattern and label rule.

---

### User Story 3 - One source for future Qt styling (Priority: P2)

A later GUI feature loads one JSON token file to build palettes and style sheets. Tokens include typography, spacing,
control sizes, radii, focus ring, motion (with reduced-motion values), colour roles mapped to Qt palette roles, status
tokens (with words and icon names) and icon inventory.

**Independent Test**: the checker validates the JSON schema, the Qt role mapping names, that every icon file exists,
is original SVG (no embedded raster, no external references) and has a text label.

### Edge Cases

- Disabled text is exempt from contrast minimums (WCAG) but must still be listed and marked exempt, never used for meaningful information.
- Status colours must never be the only cue: each status token has a word and an icon shape.
- The OS high-contrast mode may override colours; the high-contrast theme maps to Windows system colour roles.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A token inventory MUST define themes light, dark and high-contrast with the same set of colour tokens.
- **FR-002**: Every allowed foreground/background combination MUST be declared as a pair with kind text, large-text or ui; the checker computes WCAG 2.2 contrast and enforces 4.5:1, 3:1 and 3:1 (7:1 for text in high contrast).
- **FR-003**: Typography tokens MUST follow a type ramp with sizes in pixels, minimum 12 px, sentence case and no italics for status.
- **FR-004**: Spacing tokens MUST use a 4 px grid; control size tokens MUST be at least 24 px for interactive targets.
- **FR-005**: A 12-colour track palette per theme MUST be assigned by stable track ID (index = ID mod 12), meet 3:1 against the roll canvas and keep a minimum pairwise difference under normal and simulated colour-vision-deficiency views.
- **FR-006**: Status tokens MUST exist for Saved, Saving, Not saved, Save failed, Offline, Draft, Accepted, Proposal, Uncertain, Locked, each with label, icon and colour; their colours meet text contrast on the window background.
- **FR-007**: Icons MUST be original SVG files in docs/round3/design/icons with a title, no raster images, no external references, drawn on a 16 px grid, single colour (currentColor).
- **FR-008**: The JSON MUST include a mapping to Qt palette colour roles and a mapping of the high-contrast theme to Windows system colour roles.
- **FR-009**: A Markdown design-system document MUST present the tokens, the computed contrast table (generated, freshness-checked) and usage rules.
- **FR-010**: A checker with a negative self-test MUST verify FR-001..FR-013.
- **FR-011**: A focus-ring token MUST reach 3:1 against the window and base surfaces in every theme.
- **FR-012**: Every motion token MUST have a reduced-motion value of 0 ms.
- **FR-013**: For more than 12 tracks colours repeat; pattern index (ID div 12) mod 4 and the track number label disambiguate.

### Key Entities

- **Token**: name, value per theme, kind.
- **Pair**: foreground token, background token, kind, threshold, computed ratio.
- **Track palette entry**: index, colour per theme, pattern, label rule.
- **Status token**: id, label, icon, colour token.
- **Icon**: file, title, grid, use.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of declared pairs meet their threshold in all three themes.
- **SC-002**: Track palette: 12 of 12 colours at least 3:1 on the canvas; minimum pairwise CIELAB difference at least 15 under normal, protan, deutan and tritan simulation.
- **SC-003**: 100% of icons valid and original; 10 status tokens complete.
- **SC-004**: Negative self-test detects 100% of seeded defect classes.

## Assumptions

- Computed ratios are design targets; they are not a WCAG conformance claim for the built application (constitution VI).
- Colour-vision simulation is a heuristic screen, not a model of any individual's vision; no testing with colour-blind people was performed.
- Track colours are original values found by the project's own search over sRGB; no third-party palette values copied.
- The current studio has light/dark/high-contrast actions (actionThemeLight, actionThemeDark, actionThemeHighContrast); this feature defines tokens for them, it does not change GUI code.
