# Research notes: MG-436 Timeline navigation

Sources: S510, S511, S512, S514 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S510 Ableton Live 12 manual, 6.1 Layout; 6.2 Navigation and Zooming | An overview shows the whole arrangement with an outline of the visible part (drag/click to move, double-click to show all); zoom to the time selection; +/- zoom; Follow keeps the playhead in view and pauses on manual scrolling | Strip with window outline and click-to-centre; fit song/section/selection; anchored +/- zoom; follow suspended by manual scroll | Scroll-only navigation | `core.timeline_navigation`, `test_timeline_view` |
| S511 Cockburn, Karlson, Bederson 2009 (abstract) | Overview+detail separates views spatially; zooming separates them in time; focus+context distorts | Overview strip plus linear zoom; no distortion so ticks stay exact | Fisheye time axis | overview window equals the visible range exactly |
| S512 Shneiderman 1996 (bibliographic record only) | Task-by-data-type taxonomy paper (overview-first framing; content not re-read) | Open fitted to the whole song; one action to detail | Open at bar 1 at a fixed zoom | fit song at many widths |
| S514 Qt QAbstractScrollArea | Subclasses set scroll bar range/value/page step, react to scroll bar changes and paint the viewport | Model-owned integer viewport mirrored into a QScrollBar; never a full-song-sized widget | Painting the whole song in a QScrollArea | scroll bar sync test |

Design notes (project decisions, not source claims):

- One shared playhead model (tick, follow preference) drives every view; each view maps the same tick with its own
  exact integer viewport.
- Zoom changes by factors of two on the rational MG-408 zoom and stays inside its proven bounds.

## Limits

- Product documentation, a survey abstract and a bibliographic record; no usability or performance evidence. Timings
  printed by the tests are measurements on the build machine only.
