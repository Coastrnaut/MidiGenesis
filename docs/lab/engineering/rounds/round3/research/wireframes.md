# Research notes: MG-311 Wireframes

Sources: S382, S387, S388 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S387 SVG 2, document structure | Outermost svg width/height give intrinsic size; viewBox lets it scale; title and desc are descriptive children | Each wireframe declares its exact target size and carries the conceptual label in its title | PNG mockups (look like screenshots, not diffable) | Checker: width, height, viewBox, title label |
| S388 WCAG 2.2 | Contrast and target-size minimums; colour never the only cue | 12 px minimum text, controls at least 24 px high, neutral greys, status with words and shapes | Colour-coded wireframes | Checker: font size and grey-only fills |
| S382 Ableton Live 12, Live Concepts | Main views over the same tracks, switched by keyboard and selectors | Workspace tabs with Ctrl+1..5 on every workspace wireframe | Separate windows per workspace | Checker: each workspace wireframe annotates a keyboard route |

## Decisions recorded

- Layout specifications are hand-written (screens.json); a deterministic project script draws them so both sizes
  follow one responsive rule; the checker fails on any drift between the specification and the SVG files. The
  request said "hand-authored SVG"; this divergence is deliberate and recorded in the spec clarifications.
- The annotation legend overlays the drawing in the corner that covers the fewest annotated targets; callout
  numbers are never covered. The full annotation table is in docs/lab/engineering/rounds/round3/ux/wireframes.md.

## Limits

Conceptual drawings, not screenshots and not usability evidence. Compared with MG-303 task flows when merged.
