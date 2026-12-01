# Data model: MG-532 Noncolor cues

No persisted data.

- **CueState**: category (lock | proposal | layer), surface (`roll.note`, `roll.layer`, `timeline.lane_header`, `timeline.clip`, `timeline.marker`, `timeline.lane_selection`, `overlay.status`), state (e.g. `locked`), outline (None/Thin/Thick/Dashed), pattern (Solid/Diagonal/Dots/CrossHatch), text (badge or words). Unique (surface, state).
- **CueDefect**: surface, stateA, stateB, reason ("same outline, pattern and text").
- **CueTile**: index into the catalogue, rectangle (x, y, 72, 28) in the board.
- **View**: normal, protan, deutan, tritan (severity 1.0), greyscale (L*). Distinguishable: ≥ 0.5% of tile pixels with ΔE ≥ 10 (greyscale |ΔL*| ≥ 10).
