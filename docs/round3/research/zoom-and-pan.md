# Research notes: MG-418 Zoom and pan

Sources: S564, S565 (new); S428 (Qt High DPI, existing register entry) as background. Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S564 Ableton Live 12 manual 10.2 | Ctrl+wheel zooms time, Alt+wheel changes key-track height, wheel over the note ruler scrolls octaves; double-click a ruler fits the selection (or clip notes); Page Up/Down scroll an octave; Z zooms to the selection, X to the whole clip | Same modifier and key conventions so DAW habits transfer; zoom anchored at the pointer | Zoom buttons only; Ctrl for vertical zoom | `core.pianoroll_navigation`, `test_layered_roll_navigation` |
| S565 Qt QWheelEvent | angleDelta in eighths of a degree, 120 per typical notch; finer wheels send smaller deltas to accumulate; pixelDelta unreliable/platform-specific | Accumulate per action; one zoom step per 120 units; proportional scrolling with remainders | Act per event; pixelDelta | Accumulation equivalence 8 x 15 == 120 |

Design notes (project decisions):

- Exact ladders (rational zoom, integer rows) so the anchored-zoom invariant and pan round trips are provable with
  integer arithmetic; the anchor is the MG-408 `zoomedAt` invariant (the anchor pixel's first tick stays inside it).
- Display scales: Qt delivers logical (device-independent) coordinates, fractional at 125%/150% (S428); the roll
  floors them to the containing logical pixel. Scale factors 1.25/1.5/2 are emulated with Qt's scale-factor setting in
  offscreen tests; no physical monitor was measured.

## Limits

- No smooth/animated zoom, pinch gestures, scroll bars or minimap. No human evaluation.
