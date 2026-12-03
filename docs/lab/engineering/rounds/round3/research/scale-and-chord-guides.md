# Research notes: MG-425 Scale and chord guides

Sources: S618, S619 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S618 Ableton Live 12 manual 10.6 Folding and Scales | Highlight the key tracks of the clip's scale (stronger root highlight), toggled with K; fold to scale hides other rows; no chord highlighting | Scale rows of the key in force, tonic emphasised, one-key toggle; extended to chord tones (J) | Fold to scale; snapping notes to the scale | `core.pianoroll_guides`, `test_layered_roll_guides` |
| S619 W3C WCAG 2.2 Understanding SC 1.4.1 Use of Color | Colour must not be the only means of conveying information; add text, icons or patterns | Dotted/diagonal patterns, thick outlines for tonic/root, text labels per region | Colour tints only; legend only | Pattern/outline/label checks |

Design notes (project decisions):

- Variable harmony: guides follow the song's key changes (by bar, the later change at the same bar wins) and chord
  progression (a later-starting chord ends the previous one; zero-length chords ignored); the last key region runs to
  the end of the tick domain.
- Guides are drawn after the background rows and before grid lines and notes; labels in the Label layer; drawing is
  clipped to the view (one rectangle per visible region and row).
- The roll starts with both guides off so existing views and fixtures are unchanged; K and J toggle them; guides never
  change notes, the selection or the song.

## Limits

- No colour-vision or user evaluation; automated checks only.
