# Data model: MG-533 Contrast validation

No persisted data (the theme name is the existing per-user setting `ui/theme`).

- **ContrastRow**: theme (light | dark | high-contrast), foreground (role or token name), background, kind (text | nontext | exempt), ratio (WCAG 2.2, unrounded; printed to 2 decimals), target (4.5, 3.0, or 0 for exempt), pass (ratio >= target).
- **Document table**: `| theme | foreground | background | kind | ratio | target | result |`, one row per ContrastRow, themes in the order light, dark, high-contrast.
