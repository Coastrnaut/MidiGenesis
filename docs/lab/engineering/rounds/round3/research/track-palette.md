# Research notes: MG-410 Track palette

Sources: S427 (new), S388, S390, S391 (registered by MG-312; MG-410 added to their informs lists).
Paraphrased; design inputs only. The palette values are MG-312's (docs/lab/engineering/rounds/round3/design/tokens.json); MG-410 adds none.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S427 WCAG 2.2 Understanding 1.4.1 Use of Color | Colour must not be the only visual means; add shape, pattern or text; colour plus pattern and colour plus text are sufficient techniques | Track label and pattern besides colour; state by outline style and label text | Lightness steps only (cannot separate 12 hues) | `core.pianoroll_palette`: 24 state combinations distinct without colour; same-colour tracks differ by pattern or label |
| S388 WCAG 2.2 | Relative luminance and contrast ratio; 3:1 non-text, 4.5:1 text | Palette and custom colours >= 3:1 against both canvases; labels >= 4.5:1 | APCA (not a Recommendation) | Contrast values equal the MG-312 reference within 1e-9 |
| S391 Machado et al. 2009 | Physiologically based CVD simulation matrices | Pairwise dE >= 15 under protan, deutan, tritan simulation | Brettel/Vienot model (would disagree with the design check) | Lab values per view equal the reference within 1e-9 |
| S390 Okabe and Ito | Use colour-blind-friendly colours and do not rely on colour alone; label directly | Direct labels on notes (track number), not only a legend | Legend only | Label presence in the draw list and raster test |

## Measured (computed by tests, not claims about people)

- Palette contrast and dE: printed by `core.pianoroll_palette` and recorded in .autonomy/evidence/MG-410/verification.log.
- Label ink (black or white) minimum contrast over all palette colours, themes and context blends: about 4.59:1.
  Theme text tokens would reach only about 3.89:1 in the dark theme, hence black/white ink.

## Limits

- Simulation is not a substitute for people with colour-vision deficiency; none were consulted.
- High-contrast theme labels on coloured notes reach 4.5:1, not the 7:1 target MG-312 set for theme text pairs; when
  a Windows contrast theme is active, system colours take precedence (S395, MG-312).
- Notes narrower than 24 px show outline cues only; full state text is available via `cuesFor` for the accessible
  note list (MG-527+).
