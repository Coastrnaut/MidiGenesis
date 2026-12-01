# Research: MG-403 Theme tokens

Sources S762, S763 (docs/research/sources.json); earlier S389 (WCAG non-text contrast), S392/S393 (QPalette,
QStyleHints), S427 (use of colour), S343/S395 (Windows contrast themes). Note docs/round3/research/mg-403-theme-tokens.md.

- Decision: icons are the project's 16 MG-312 vector drawings, painted in the control's text colour beside the text.
  Rationale: S762 (vector icons stay sharp; monochrome icons in the foreground colour follow state and theme; icons
  only where the meaning is clear; icon with label). Alternatives: Segoe Fluent Icons, PNG sets, Qt SVG module.
- Decision: a QIconEngine paints at the requested size and device pixel ratio. Rationale: S763.
- Decision: Follow system theme is the default; high contrast wins over dark. Rationale: S343/S395 (contrast themes
  must be honoured), S393 (colour-scheme hint). Alternatives: light default (the pre-feature state showed system
  colours mixed with light canvases, found by the MG-402 real-host renders).
- Decision: the application palette is set too, so menus and popups created after a change use the theme.
