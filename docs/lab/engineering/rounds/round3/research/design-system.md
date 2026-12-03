# Research notes: MG-312 Design system

Sources: S388..S395 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S388 WCAG 2.2 | Text 4.5:1 (large 3:1), non-text 3:1, colour not sole cue, 24 px targets; luminance and ratio formulas | Every declared pair computed in every theme; 24 px minimum control | APCA (not a W3C Recommendation) | `design.tokens` computes ratios with the published formula |
| S389 WAI Understanding 1.4.11 | UI component boundaries, states and focus indicators 3:1 against adjacent colours; disabled exempt | Border, focus, accent and bar lines declared as ui pairs; disabled text marked exempt | Ignore non-text contrast | Focus pair required against window and base |
| S395 Microsoft contrast themes | Contrast themes typically 7:1 or more; system colour pairs; do not hard-code colours in high contrast | High-contrast theme thresholds text 7, ui 4.5; mapping to system colour roles | Treat high contrast as dark theme | Missing system-colour mapping fails the check |
| S390 Okabe and Ito | Palette design for colour-vision deficiency; simulations approximate; consult affected people | Distinguishable palette plus non-colour cues | Copy a published palette (values only as image) | Own search + CVD check |
| S391 Machado et al. 2009 | Published dichromacy simulation matrices | Minimum CIELAB distance 15 under all simulated views | Hue-only spacing | Palette collision test in the self-test |
| S392 Qt QPalette | Colour roles and groups; Accent since 6.6 | Token-to-role mapping in JSON | Style sheets only | Unknown role fails |
| S393 Qt QStyleHints | System colour scheme; overrides from 6.8; accessibility hints from 6.10 | Explicit theme choice; follow system where available | Automatic switching without a visible setting | Documented, implementation later |
| S394 Microsoft typography | Windows 11 type ramp, minimum 12 px regular, sentence case, semibold emphasis | Ramp 12/14/20/28 px, no bundled font | Custom font (licensing, size) | Font size check |

## Palette search (reproducible description)

Candidates: every sRGB colour on a 17-step grid with contrast ≥ 3.2 against all canvas colours of the theme and
CIELAB chroma ≥ 25 (light: L* ≥ 30; dark: L* ≤ 86). Greedy farthest-point selection from a seed (light #0055BB,
dark #77AAFF) maximising the minimum ΔE76 over normal, protan, deutan and tritan views. Results: light minimum ΔE
16.2, dark 17.9 (recomputed by the checker). The values are this project's own; the search script was a one-off
agent tool and is described here rather than committed; the committed checker independently verifies the result.

## Limits

- Simulation is not a substitute for people with colour-vision deficiency; none were consulted.
- Ratios are computed for flat colours; anti-aliasing, opacity and display calibration are not modelled.
- Machado matrices applied to linearised sRGB; the source page does not state the colour space.
