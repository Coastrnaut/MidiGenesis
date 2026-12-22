# Research: MG-2787

## R1 Which canvas
- Decision: the piano roll draw list (MG-407/410), the one custom-drawn canvas whose text colours are data; it is
  measured without pixels, so the measurement does not depend on fonts or the offscreen platform.
- Alternatives: rasterising widgets and sampling pixels (anti-aliasing makes ink colour ambiguous; rejected).

## R2 Colour under a text
- Decision: start from the draw list's first Background rectangle covering the point, then every later rectangle that
  covers the anchor + (1,1) in paint order, source-over composited (blendOver). Lines are ignored (1 px).

## R3 Bridge rules (mirroring Axe.Windows error rules)
- uia.bounds_empty (BoundingRectangleNotAllZeros / NotNull): a visible element with width or height 0.
- uia.bounds_outside_parent (BoundingRectangleContainedInParent): a visible element not inside its visible parent
  (1 px tolerance); scroll areas' clipped children are exempt when the parent is a viewport.
- uia.name_whitespace (NameNotWhiteSpace): a name made only of white space.
- uia.name_length (NameIsReasonableLength): a name over 512 characters.
- (dropped) help text equal to the name: not confirmed as an Axe.Windows error rule; see spec Clarifications.

## R4 Reading order on panels
- Decision: the MG-608 rule (upward move over 24 px, more than one is a finding) applied to each dock panel's own Tab
  cycle (controls inside the panel, in focus-chain order).

## R5 Prompt recovery
- Decision: on the Compose page, put text in the description, refuse (empty-after-trim is not possible with text, so
  use the unavailable-AI and no-song refusals), then check text, focus and the next Tab target.
