# Research notes: MG-403 Theme tokens

Sources: S762, S763 (docs/lab/engineering/research/sources.json); earlier S343/S395 (Windows contrast themes), S389 (WCAG non-text
contrast), S392/S393 (QPalette, QStyleHints), S427 (use of colour). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S762 Microsoft, Icons in Windows apps (Know when to use icons; Use the right type of icon; BitmapIcon) | Icons only where the meaning is clear and simple at small sizes; vector icons stay sharp at any size; monochrome icons in the foreground colour follow state and theme; icons can pair with a label | The 16 original MG-312 vector drawings in the control's text colour, beside the text, keep the text's contrast and stay sharp at 100-200% | Segoe Fluent Icons font; PNG sets; Qt SVG module | `core.shell_icons`, `test_theme_tokens` |
| S763 Qt 6 QIconEngine (paint, pixmap, scaledPixmap) | A custom engine paints an icon per size, mode and state; the scale is the device pixel ratio | Painting at the device pixel ratio needs no per-scale assets | Fixed 16 px pixmaps | `test_theme_tokens` (`_200`) |

Design notes (project decisions):

- Found by the MG-402 real-host renders: no theme was applied at start, so a Windows host in dark mode showed dark
  menus and header beside light canvases. Follow system theme is now the default (high contrast first, then dark,
  else light); an explicit Light, Dark or High contrast choice is kept and ignores the system.
- The theme palette is set application-wide as well as on the window, so menus and popups created later match.
- Studio 2.0 canvases (layered roll, timelines, track manager) receive the theme from the shell; custom track colours
  chosen in the track manager now reach the layered roll's palette (MG-410 contrast fallback unchanged).
- No copied artwork: the only icons are the 16 MG-312 drawings, embedded at build time; `docs.artwork` fails on any
  image, icon-font or resource file in the sources and on any icon not titled as a MidiGenesis original.

## Limits

- Contrast figures are design targets measured on palette colours, not a conformance claim.
- The real Windows high-contrast themes (with their own colours) are mapped to the token high-contrast theme; using
  the system's exact high-contrast colours is not implemented. Real-monitor and Narrator checks are owner-pending.
