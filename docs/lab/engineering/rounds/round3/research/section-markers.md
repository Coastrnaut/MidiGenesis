# Research notes: MG-433 Section markers

Sources: S510, S513 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S510 Ableton Live 12 manual, 6.4 Locators; 6.9 Selecting Clips and Time | Named locators mark points that can be jumped to; dragging in the background selects a timespan | Musicians navigate by named song positions; MidiGenesis sections carry lengths, so a marker can select a whole region in one click | Point locators only | `core.timeline_markers`: every-pixel hit oracle returns the exact section region |
| S513 WCAG 2.2 SC 2.5.7 Dragging Movements | Dragging needs a single-pointer alternative; clicking a track/target is acceptable | One click selects a whole section; keyboard previous/next adds a pointer-free path | Drag-only range selection | `test_timeline_view`: click and Left/Right emit the same section region |

Design notes (project decisions, not source claims):

- Times are exact integer microseconds from the MIDI tempo map (floor), never accumulated doubles, so markers stay
  exact across tempo changes on long songs.
- Drawing and hit testing share one rectangle function on the MG-408 integer viewport; overlapping markers resolve to
  the one drawn on top.
- Kind is shown as text and a description is exposed to screen readers; colour is not the only cue.

## Limits

- Product documentation and an accessibility criterion used as design targets; no usability evidence.
