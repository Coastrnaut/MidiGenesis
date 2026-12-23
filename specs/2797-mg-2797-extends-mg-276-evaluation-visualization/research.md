# Research: MG-2797

## Light or dark

- Decision: dark when `palette.color(QPalette::Base).lightness() < 128`.
- Rationale: the token themes have base #FFFFFF (light), #26272B (dark), #000000 (high contrast); the default Qt palette
  base is white. One threshold separates them and needs no theme name inside the plot.
- Alternatives: pass the theme name (couples the plot to the studio settings); read `Qt::ColorScheme` (does not follow
  the studio's own theme choice).

## Dark colours

- Decision: ink #96C8FF, tension #FF7878, energy #6EDC8C, frame = palette mid (border token).
- Rationale: WCAG 2 contrast against #26272B: tension about 5.6:1, energy about 8.9:1; against #000000 higher still; both
  above the 3:1 non-text minimum (WCAG 2.1 SC 1.4.11). Red-ish and green-ish hues keep today's meaning.
- Alternatives: derive from the palette's accent and link colours (theme-dependent contrast, untestable target).

## Light output unchanged

- Decision: light branch returns today's constants and the base colour as background.
- Rationale: light and default bases are pure white, so every pixel equals today's image; test compares against an image
  drawn with the fixed colours (white background) pixel for pixel.
