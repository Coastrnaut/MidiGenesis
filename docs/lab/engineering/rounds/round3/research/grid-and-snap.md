# Research notes: MG-417 Grid and snap

Sources: S562, S563 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S562 Ableton Live 12 manual 6.10, 10.2.1, 10.5.5, 10.5.11 | Selectable fixed/adaptive grid with triplet toggle and snap toggle; a held modifier bypasses snapping; edits snap with the original offset kept; quantize with grid value, starts/ends and amount | Grid value + snap toggle + per-gesture Alt override; quantize with starts/ends/strength shown before applying | Offset-keeping magnet; adaptive-only grid | `core.pianoroll_snap`, `test_layered_roll_snap` |
| S563 Fender Studio Pro "The Grid" | Note values 1/1..1/64 with triplet 3:2, quintuplet 5:4, septuplet 7:8; start/end strength percentages; range | General n:m tuplets; strength 1..100 % | Triplets only; floating positions | `core.pianoroll_snap` tuplet and strength cases |

Design notes (project decisions):

- Exactness: positions are bar start + floor(k x step) with the step as a reduced rational; never accumulated.
  Positions restart at each bar of the meter map, so every bar line is on the grid in 7/8, 5/16 and similar bars.
- Absolute snapping (nearest, ties earlier) of the pressed note; the selection moves together. Magnet snapping with
  the original offset (S562) is not adopted: its result depends on the starting offset, which conflicts with the
  "exact positions" acceptance; quantize provides the explicit "put on grid" action.
- Strength rounding is toward the grid (ceil of the partial distance), so 1 % still moves an off-grid note by at
  least one tick and 100 % lands exactly.

## Limits

- Swing, groove, quantize range and adaptive grids are not implemented. No listening or user study.
