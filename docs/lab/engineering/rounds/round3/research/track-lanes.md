# Research notes: MG-434 Track lanes

Sources: S510, S427 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S510 Ableton Live 12 manual, 6.1 Layout | Clips sit in per-track lanes stacked vertically | Per-section clip blocks per track lane, coloured like the track in the editor | Miniature note drawings at overview zoom | `core.timeline_lanes`: clip blocks at exact clip bounds; density oracle |
| S427 WCAG 2.2 Understanding SC 1.4.1 Use of Color | Colour must not be the only means of conveying information; add text or pattern | M/S/L text badges, lane descriptions and the MG-410 pattern/label in addition to colour | Colour-only state (dimmed lanes for mute) | `core.timeline_lanes`: 16-case cue truth table |

Design notes (project decisions, not source claims):

- Lane colours call the MG-410 `trackStyle` function used by the piano roll, keyed by stable track ID, so the two views
  cannot drift; custom colours rejected for contrast fall back identically.
- One shared selection model (view state) is the only selection; a synchronizer applies its active track to the MG-409
  layer model, which keeps its own rule that hidden layers cannot be active and reports refusals.
- Thumbnails are exact per-column sounding-note counts from the MG-407 interval index.

## Limits

- Product documentation and an accessibility criterion as design targets; no usability evidence.
