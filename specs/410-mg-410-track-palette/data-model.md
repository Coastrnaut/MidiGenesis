# Data Model: MG-410 Track palette

| Entity | Fields | Rules |
|---|---|---|
| Theme | Light, Dark, HighContrast | token names "light", "dark", "high-contrast" |
| TrackPalette | light[12], dark[12] (Rgba), patterns[4] (Solid, Diagonal, Dots, CrossHatch), highContrastUses ("dark"), per-theme colours: canvas, canvasAlt, text, gridBar, textDisabled, focus | parsed from tokens; refusals `pianoroll.tokens_malformed` |
| TrackStyle | color, pattern, label (decimal track ID), custom (applied bool), customRejected (bool), customRatio (double) | index = id mod 12, pattern = (id div 12) mod 4 |
| NoteState (bit flags) | Context=1, Locked=2, Selected=4, ProposedAdd=8, ProposedRemove=16 | add and remove are mutually exclusive |
| NoteCues | outline (None/Thin/Thick/Dashed), overlay (optional CrossHatch), text | Selected->Thick; else Locked or Proposed->Dashed; else Context->Thin; else None. Text = badges ("L", "+", "x" in that order) + label, label in parentheses for Context |
| PaletteReport | per theme: min contrast vs canvases, per view: min ΔE and pair | thresholds 3.0 and 15.0 |

Custom colour check: contrast against canvas and canvasAlt of the theme >= 3.0, else fallback with
`customRejected = true` and the smaller measured ratio.
