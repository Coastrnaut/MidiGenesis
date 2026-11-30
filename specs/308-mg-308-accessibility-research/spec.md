# Feature Specification: MG-308 Accessibility research

**Feature Branch**: `308-mg-308-accessibility-research`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-308 Accessibility research: Map keyboard, contrast, color redundancy, focus and screen reader requirements to Qt. Native desktop checklist with measurable contrast and navigation criteria."

## Clarifications

### Session 2026-11-30

Answered autonomously with documented, reversible defaults; no owner approval implied.

- Q: Which conformance level is the design target? → A: WCAG 2.2 AA criteria as design targets (selected AAA items 1.4.6 and 2.4.13 as stretch notes); no conformance claim.
- Q: How are blended (semi-transparent) note colours computed? → A: Linear blend of 8-bit sRGB channel values (alpha compositing in gamma-encoded space, as Qt raster painting does by default), rounded to integers before computing luminance; the assumption is stated next to the table.
- Q: What is the pixel unit for target size on Windows? → A: Windows effective (device-independent) pixels at 100% scaling, per WCAG2ICT's mapping of CSS pixels; 24 x 24 at 100% scales with the display scale factor.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accessibility owner uses a measurable desktop checklist (Priority: P1)

The owner of the accessibility features (MG-527..MG-541) and every Round 3 UI feature uses a native Windows desktop
checklist where each item names the requirement, its WCAG 2.2 or platform reference, a measurable pass criterion
(ratio, size, key, count or announced property), how it maps to Qt Widgets, the test (automated or manual) and the
owning features.

**Why this priority**: Without measurable criteria, accessibility cannot be gated.

**Independent Test**: The checklist covers the required success criteria and each item has a measurable criterion
and a labelled test.

**Acceptance Scenarios**:

1. **Given** the checklist, **When** the piano-roll owner looks up keyboard access, **Then** the item states the
   exact keyboard operations required and the Qt mechanism (focus policy, key handling, accessible interface
   children) plus the test.

### User Story 2 - Contrast is calculated, not asserted (Priority: P2)

The theme owner sees a contrast table computed from the actual theme colours in the current code, with the target
for each pair and whether it meets it; the checker recomputes every ratio.

**Independent Test**: Changing a hex colour or ratio in a copy of the note makes the checker fail.

### User Story 3 - Automated and manual evidence stay separate (Priority: P3)

Manual checks (Narrator, contrast themes, Accessibility Insights) are labelled manual and never counted as automated
passes; nothing claims conformance.

### Edge Cases

- WCAG is web-oriented: desktop applicability is through WCAG2ICT; CSS pixels map to Windows effective pixels.
- System high contrast overrides app colours: the checklist covers detection and fallback for Qt versions without
  the contrast preference API.
- Colours blended with transparency: computed under a stated blending assumption.
- The light theme uses the platform style palette, not code constants: its ratios are measured at runtime by the
  owning feature, not computed here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The checklist MUST include items for at least these WCAG 2.2 criteria: 1.1.1, 1.3.1, 1.4.1, 1.4.3,
  1.4.11, 2.1.1, 2.1.2, 2.1.4, 2.2.2, 2.4.3, 2.4.7, 2.4.11, 2.5.7, 2.5.8, 3.3.1, 4.1.2, 4.1.3, plus platform items for
  high contrast, reduced motion and screen-reader smoke testing.
- **FR-002**: Every item MUST have a measurable criterion containing a number, key name or named property.
- **FR-003**: Every item MUST have a test prefixed `Automated:` or `Manual:` and owning features (MG-302..MG-581).
- **FR-004**: The note MUST include a contrast table with hex colours taken from cited code lines, computed ratio
  (two decimals), target and result; the checker MUST recompute ratios with the WCAG relative-luminance formula and
  verify the result.
- **FR-005**: The note MUST state the WCAG formula, thresholds and the desktop pixel mapping, and that the checklist
  is a design target, not a conformance claim.
- **FR-006**: Sources S335-S344 MUST be registered with Round 3 fields.
- **FR-007**: Common rules (sections, evidence marker, no observed-user wording).

### Key Entities

- **Checklist item**: ID, requirement, reference, criterion, Qt mapping, test, features.
- **Contrast measurement**: ID, foreground, background, context, ratio, target, result, colour source.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the listed criteria in FR-001 have at least one checklist item.
- **SC-002**: 100% of contrast rows recompute to the stated ratio within 0.01 and the stated result.
- **SC-003**: At least 20 checklist items, each with a measurable criterion and labelled test.
- **SC-004**: Negative self-test detects a wrong ratio, a wrong result, a missing required criterion, and an
  unlabelled test.

## Assumptions

- Qt 6.5+ baseline; newer accessibility hints (6.10/6.12) are optional with fallbacks.
- Manual reviews with Narrator and Accessibility Insights are owner/manual activities, not performed in this feature.
- No participant study (owner decision).
