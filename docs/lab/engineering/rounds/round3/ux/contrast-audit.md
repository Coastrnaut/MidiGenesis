# Theme contrast audit (MG-533)

The studio's light, dark and high-contrast themes take every audited colour role from the MG-312 design tokens
(`docs/lab/engineering/rounds/round3/design/tokens.json`). This audit reads the colours the studio window actually holds after
View > Light theme, Dark theme or High contrast, and computes WCAG 2.2 contrast ratios (unrounded) against design
targets: 4.5:1 for normal text and 3:1 for focus, selection and control boundaries. These are design targets. The
audit makes no claim that the studio, or any part of it, satisfies WCAG; it measures the listed pairs only.

CTest `test_contrast_audit` recomputes the table below from the live window and fails when any non-exempt pair is
below its target or when this table differs from the live audit.

Mapping note: the token file maps the highlight role to `selection`. The studio maps it to `focus` (and highlighted
text to `textOnAccent`), because the piano roll and timeline canvases draw their 2 px focus outline in the highlight
colour (MG-528); the pale `selection` token would make that outline almost invisible against the canvas.

<!-- contrast-audit:begin -->

### light

| Theme | Foreground | Background | Kind | Ratio | Target | Result |
|---|---|---|---|---|---|---|
| light | WindowText | Window | text | 16.04:1 | 4.5:1 | pass |
| light | Text | Base | text | 17.17:1 | 4.5:1 | pass |
| light | Text | AlternateBase | text | 16.04:1 | 4.5:1 | pass |
| light | ButtonText | Button | text | 17.17:1 | 4.5:1 | pass |
| light | HighlightedText | Highlight | text | 6.39:1 | 4.5:1 | pass |
| light | ToolTipText | ToolTipBase | text | 17.17:1 | 4.5:1 | pass |
| light | PlaceholderText | Base | text | 8.74:1 | 4.5:1 | pass |
| light | Link | Base | text | 6.39:1 | 4.5:1 | pass |
| light | Link | Window | text | 5.96:1 | 4.5:1 | pass |
| light | LinkVisited | Base | text | 6.39:1 | 4.5:1 | pass |
| light | Highlight (focus and selection) | Base | nontext | 6.39:1 | 3.0:1 | pass |
| light | Highlight (focus and selection) | Window | nontext | 5.96:1 | 3.0:1 | pass |
| light | Dark (control borders) | Window | nontext | 4.71:1 | 3.0:1 | pass |
| light | Dark (control borders) | Base | nontext | 5.04:1 | 3.0:1 | pass |
| light | canvas text | canvas | text | 17.17:1 | 4.5:1 | pass |
| light | canvas text | canvasAlt | text | 16.04:1 | 4.5:1 | pass |
| light | canvas gridBar | canvas | nontext | 3.65:1 | 3.0:1 | pass |
| light | canvas focus | canvas | nontext | 6.39:1 | 3.0:1 | pass |
| light | WindowText (disabled) | Window | exempt | 3.03:1 | exempt | exempt |
| light | Text (disabled) | Base | exempt | 3.24:1 | exempt | exempt |

### dark

| Theme | Foreground | Background | Kind | Ratio | Target | Result |
|---|---|---|---|---|---|---|
| dark | WindowText | Window | text | 13.98:1 | 4.5:1 | pass |
| dark | Text | Base | text | 12.65:1 | 4.5:1 | pass |
| dark | Text | AlternateBase | text | 13.98:1 | 4.5:1 | pass |
| dark | ButtonText | Button | text | 11.20:1 | 4.5:1 | pass |
| dark | HighlightedText | Highlight | text | 9.29:1 | 4.5:1 | pass |
| dark | ToolTipText | ToolTipBase | text | 11.20:1 | 4.5:1 | pass |
| dark | PlaceholderText | Base | text | 7.37:1 | 4.5:1 | pass |
| dark | Link | Base | text | 7.08:1 | 4.5:1 | pass |
| dark | Link | Window | text | 7.82:1 | 4.5:1 | pass |
| dark | LinkVisited | Base | text | 7.08:1 | 4.5:1 | pass |
| dark | Highlight (focus and selection) | Base | nontext | 7.08:1 | 3.0:1 | pass |
| dark | Highlight (focus and selection) | Window | nontext | 7.82:1 | 3.0:1 | pass |
| dark | Dark (control borders) | Window | nontext | 4.97:1 | 3.0:1 | pass |
| dark | Dark (control borders) | Base | nontext | 4.50:1 | 3.0:1 | pass |
| dark | canvas text | canvas | text | 15.06:1 | 4.5:1 | pass |
| dark | canvas text | canvasAlt | text | 13.98:1 | 4.5:1 | pass |
| dark | canvas gridBar | canvas | nontext | 3.64:1 | 3.0:1 | pass |
| dark | canvas focus | canvas | nontext | 8.42:1 | 3.0:1 | pass |
| dark | WindowText (disabled) | Window | exempt | 3.38:1 | exempt | exempt |
| dark | Text (disabled) | Base | exempt | 3.06:1 | exempt | exempt |

### high-contrast

| Theme | Foreground | Background | Kind | Ratio | Target | Result |
|---|---|---|---|---|---|---|
| high-contrast | WindowText | Window | text | 21.00:1 | 4.5:1 | pass |
| high-contrast | Text | Base | text | 21.00:1 | 4.5:1 | pass |
| high-contrast | Text | AlternateBase | text | 21.00:1 | 4.5:1 | pass |
| high-contrast | ButtonText | Button | text | 21.00:1 | 4.5:1 | pass |
| high-contrast | HighlightedText | Highlight | text | 16.75:1 | 4.5:1 | pass |
| high-contrast | ToolTipText | ToolTipBase | text | 21.00:1 | 4.5:1 | pass |
| high-contrast | PlaceholderText | Base | text | 21.00:1 | 4.5:1 | pass |
| high-contrast | Link | Base | text | 14.86:1 | 4.5:1 | pass |
| high-contrast | Link | Window | text | 14.86:1 | 4.5:1 | pass |
| high-contrast | LinkVisited | Base | text | 14.86:1 | 4.5:1 | pass |
| high-contrast | Highlight (focus and selection) | Base | nontext | 16.75:1 | 3.0:1 | pass |
| high-contrast | Highlight (focus and selection) | Window | nontext | 16.75:1 | 3.0:1 | pass |
| high-contrast | Dark (control borders) | Window | nontext | 21.00:1 | 3.0:1 | pass |
| high-contrast | Dark (control borders) | Base | nontext | 21.00:1 | 3.0:1 | pass |
| high-contrast | canvas text | canvas | text | 21.00:1 | 4.5:1 | pass |
| high-contrast | canvas text | canvasAlt | text | 19.80:1 | 4.5:1 | pass |
| high-contrast | canvas gridBar | canvas | nontext | 11.54:1 | 3.0:1 | pass |
| high-contrast | canvas focus | canvas | nontext | 16.75:1 | 3.0:1 | pass |
| high-contrast | WindowText (disabled) | Window | exempt | 8.03:1 | exempt | exempt |
| high-contrast | Text (disabled) | Base | exempt | 8.03:1 | exempt | exempt |

<!-- contrast-audit:end -->

## Exceptions

- Disabled text (inactive controls) is exempt from the text target; its ratio is listed for information and it must never carry meaning.
- Ghost notes (context notes) in the piano roll are dimmed on purpose; they are identified by outline and label (MG-532), not by contrast.
- Windows contrast themes: when one is active, its system colours take precedence (MG-312 `windowsHighContrast`); those colours are chosen by the user and are documented, not measured here.
- Native system dialogs (file dialogs, message boxes drawn by Windows) are outside the audit.
- The Fusion style derives some bevel shades from these roles; the audit covers the roles, not every pixel a style draws.

## Limitations

Automated measurement of palette roles in Qt on the offscreen platform. No Accessibility Insights or manual review was
run (owner-pending, MG-540).
