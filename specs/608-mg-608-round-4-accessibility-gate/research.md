# Research: MG-608 Round 4 accessibility gate

Sources already in the register (S410 WCAG 2.2 as design targets; MG-529/MG-533/MG-541 decisions); no new source.

- **Decision**: a separate Round 4 test reusing MG-541 helpers. **Rationale**: MG-541's recorded counts stay
  comparable; the Round 4 scan needs dialogs and per-surface states MG-541 does not open. **Alternative**: extending
  `test_accessibility_gate` (rejected: changes historical counts and doubles its 600 s run).
- **Decision**: description = `QAccessibleInterface::text(QAccessible::Description)`. **Rationale**: that is what the
  Windows UI Automation bridge exposes as help text (Qt falls back to the tool tip when no accessible description is
  set). **Alternative**: requiring `accessibleDescription` only (rejected: tool tips are a valid source).
- **Decision**: per-widget contrast from each widget's resolved palette (foreground role vs background role, or
  Text/Base for inputs) under each token palette. **Rationale**: it catches widgets that override palettes or colours;
  the token audit (MG-533) already covers the palette itself. **Limitation**: colours set only in style sheets or
  painted by custom code are not seen; noted in the report.
- **Decision**: reading order for dialogs only, with a one-row (24 px) tolerance. **Rationale**: dialogs are single
  column/row layouts; multi-column panels make row order ambiguous.
- **Decision**: Axe.Windows/Accessibility Insights not run. **Rationale**: needs an owner-approved download; listed as
  an owner-available check.
