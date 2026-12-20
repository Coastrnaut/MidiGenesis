# Data Model: Piano roll in the system high-contrast colours

## SystemContrastPairs (display only, never stored)

| Field | Meaning |
|-------|---------|
| window | content background |
| windowText | text on window |
| highlight | selection and cursor |
| highlightedText | text on highlight (kept for completeness; labels keep their black/white ink rule) |

All four are opaque colours; a non-opaque value is made opaque.

## Mapping onto the roll's render theme

| Render theme colour | Source |
|---------------------|--------|
| background, rowAlt | window |
| text, gridBar, gridBeat | windowText |
| selection (selected outline, lasso, previews, playhead, loop band) | highlight |
| track colours, patterns, outlines, labels | unchanged |

## State

The roll holds an optional set of pairs. Present only while the system high-contrast flag is on and the studio theme
choice is "Follow system theme" or "High contrast". Re-read on every theme change event.
