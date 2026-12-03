# Research notes: MG-435 Section range selection

Sources: S510, S513 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S510 Ableton Live 12 manual, 6.9 Selecting Clips and Time; 6.2 (zoom to time selection) | Dragging in the background selects a timespan; shift-click extends; a key zooms to the time selection | A time selection is a first-class scope that other commands (zoom, edit) consume | Selection only of notes in the editor | `core.timeline_range`: scopes equal a brute-force oracle; MG-436 fit-to-selection |
| S513 WCAG 2.2 SC 2.5.7 Dragging Movements | Dragging needs a single-pointer alternative | Click selects a bar or section, shift-click extends, Shift+arrows extend, Escape clears | Drag-only range selection | `test_timeline_view`: click/shift-click/keyboard parity |

Design notes (project decisions, not source claims):

- Scopes are half-open tick ranges with start-based note membership (consistent with MG-432 clips); notes sounding
  into the range are reported as held over instead of silently excluded.
- Every scope carries the song fingerprint; consumers validate it and remap on change, so an old note list is never
  applied to an edited song (Round 3 stale-revision refusal).
- The exported scope document holds IDs and counts only.

## Limits

- Product documentation and an accessibility criterion used as design targets; no usability evidence.
